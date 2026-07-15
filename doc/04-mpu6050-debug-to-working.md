# 04 —— MPU6050 从黑屏到可用：I2C 死锁、DMP 禁用到互补滤波落地

**日期**：2026-07-13
**关键词**：MPU6050, I2C 死锁, DMP HardFault, 互补滤波, 零偏校准, dt 测量, OLED 插桩
**继**: [03-mpu6050-imu-wrapper.md](03-mpu6050-imu-wrapper.md)

## 背景

03 日志写 IMU 封装时基于 DMP 假设。实际烧录后发现完全黑屏→逐行插桩→根因链：
I2C 通信死等 → DMP 代码触发 HardFault → 最终砍掉 DMP，寄存器直读 + 互补滤波落地。

## 排查过程（按时间线）

### 阶段 1：OLED 黑屏，不知道卡在哪

插桩 S1~S5 逐步加代码。发现 `NVIC_EnableIRQ(GPIOA)` 后立刻黑屏 — 原因是 `encoder.c`
的 `GROUP1_IRQHandler` 没清 MPU6050 INT (PA7) 的 flag，中断风暴饿死 main。

**修**：删掉测试用的 `NVIC_EnableIRQ`，不依赖 MPU6050 中断。

### 阶段 2：I2C 读寄存器死等

`MPU6050_getDeviceID()` 卡在 `mspm0_i2c_read` 的 `do-while(RX_DONE)`，MPU6050 不响应。
怀疑上拉/接线/SysConfig。

**二分法**：从 OLED 基线 → 逐步加 `siic->init` → `who_am_i` → `mpu init`。
TEST D 读出 WHO_AM_I=104（0x68），**I2C 通信完全正常**。

### 阶段 3：DMP_Init 黑屏（核心发现）

`DMP_Init()` 一调就黑屏，连 OLED 已刷新内容都不显示 → **不是死等，是 HardFault**。
`inv_mpu_dmp_motion_driver.c` 里的 `dmp_memory[3062]`（~3KB 固件数组）加上运行栈，
在 MSPM0G3507 的 32KB SRAM 上触发内存异常。

**关键决策**：放弃 DMP，砍掉 `inv_mpu.c` / `inv_mpu_dmp_motion_driver.c`，
改寄存器直读 + 互补滤波。

### 阶段 4：互补滤波落地

纯加速度计 roll/pitch 静态正确（水平 ~0°, 竖起来 ~85°）。

**问题 1**：陀螺灵敏度不对。`IICwriteBits` 可能没写进，陀螺默认 ±250dps 但代码按 ±2000dps 除，
角度放大 8 倍（转 90° 显示 200-300）。

**修**：确认 `MPU6050_initialize()` 可复用，不手写寄存器。

**问题 2**：yaw 漂移 ~2°/s，因为陀螺零偏 ~40 LSB 没校准。

**修**：启动时 500 次采样取陀螺零偏，积分前减掉。漂移降到 ~0.05°/s。

**问题 3**：转 90° 只显示 74°，因为硬编码 dt=5ms 但实际循环 ~6.5ms（I2C + OLED 刷新）。

**修**：每帧用 SysTick 计数器测真实 dt，消除定时误差。

## 最终架构

```
上层业务 ← imu.h (IMU_Init / Update / GetRoll / GetPitch / GetYaw / GetTempC10 / ResetYaw)
            │
            ├── imu.c (互补滤波 + 零偏校准)
            │       │
            │       ├── MPU6050.h/c (寄存器读写, siic 驱动)
            │       └── bsp_iic.c (硬件 I2C: PA0=SDA, PA1=SCL, 400kHz)
            │
            ├── test/imu_test.c (OLED 显示 R/P/Y/T)
            └── api/README.md (API 使用手册)
```

**不再依赖**：`inv_mpu.c`, `inv_mpu_dmp_motion_driver.c`, `dmpKey.h`, `dmpmap.h`（保留在 Hardware/ 但不编进工程）。

## 变更的文件

| 文件 | 动作 |
|------|------|
| `code/imu.h` | `IMU_ResetYaw/ResetAll` 新增 |
| `code/imu.c` | 完全重写：寄存器直读 + 互补滤波 + 零偏校准 + dt 测量 |
| `test/imu_test.c` | 完全重写：OLED 显示 + 零偏校准进度条 |
| `Hardware/MPU6050.c` | `DMP_Init` 改为返回错误码不复位；加 `IICreadBytes` 声明 |
| `Hardware/MPU6050.h` | 加 `IICreadBytes` 声明 |
| `small_car.c` | `IMU_Test_Run()` |
| `doc/04-*.md` | 本文 |
| `api/README.md` | 新增 API 手册 |
| `keil/*.uvprojx` | 不编 inv_mpu / inv_mpu_dmp_motion_driver（手动改，见下文） |

## Keil 工程清理

需要在 Keil `HartWare` 组里取消勾选（或删除）:
- `inv_mpu.c`
- `inv_mpu_dmp_motion_driver.c`

这两个文件不参与编译，DMP 用不到，省 ~8KB Flash。

## 教训

1. **MSPM0 32KB SRAM 不够 DMP**。`dmp_memory[]` 本身 ~3KB RO，但 C 运行时初始化要拷到 RAM，
   加上 math 栈深，HardFault 触发前看不到任何调试输出。以后涉及大静态数组的第三方代码，
   先在 `.map` 里看 RAM 占用再合入。
2. **插桩法是最可靠的嵌入式调试**。OLED 逐行显示比 printf 快、不怕 UART 没初始化。
   每次从已知基线出发，一次只加一行。
3. **dt 不能硬编码**。软浮点 M0+ 上 `atan2f` 耗时可能>1ms，加上 I2C + OLED 刷新，
   实际循环周期远大于 `delay_ms(5)`。用硬件计数器测真实 dt。
4. **两个 `.c` 定义同一全局变量** (`User_sIICDev`) 链接器不报错，随机选一个版本。
   根因是 `bsp_iic.c`（硬件 I2C）和 `bsp_siic.c`（软件 I2C）各定义一个同名对象。
   用 `IICreadBytes` 绕开函数指针路径。
5. **中断号宏不会自动生成**。MSPM0 SysConfig 对同一 GPIO Port 多个中断源的 mapping
   (`MPU6050 INT` + `ENCODER A/B` 都在 GPIOA, 不同引脚但共用一个 NVIC 号) 需要
   手动合并 handler，而不是各自定义 `GROUP1_IRQHandler`。
