# 03 —— MPU6050/DMP 姿态角封装 & OLED 显示测试

**日期**：2026-07-13
**关键词**：MPU6050, DMP, IMU, roll/pitch/yaw, OLED 浮点显示

## 背景

从 WHEELTEC 参考代码把 MPU6050 + DMP 全套（`Hardware/MPU6050.c`, `inv_mpu.c`, `inv_mpu_dmp_motion_driver.c`, `bsp_iic.c`, `bsp_siic.c`, `bsp_systick.c`, `bsp_printf.c`, `dmpKey.h`, `dmpmap.h`）搬进 `Hardware/` 目录。但底层 API 很难用：

- 直接暴露 `MPU6050_initialize()` / `DMP_Init()` / `Read_DMP()` / 全局 `Roll,Pitch,Yaw,gyro[],accel[]`
- 没有"初始化 → 读一次姿态"的语义化流程
- 姿态角/温度都是通过散落的全局变量取值

目标：像 `motor.c` 那样在 `code/` 下做一层薄封装，上层业务只 include `imu.h` 就能跑。

## 硬件

MPU6050 挂在 `I2C_0` 硬件 I2C 上（PA0=SDA, PA1=SCL, 400 kHz，见 `small_car.syscfg` I2C1 段）；`INT` 脚接 PA7（`MPU6050_INT_PIN`，本次未启用中断驱动，仅轮询 FIFO）。

底层 I2C 通道走 `bsp_iic.c` 的 `HW_IIC_Mem_Write/Read`（DriverLib `DL_I2C_*`），暴露成 `IICInterface_t User_sIICDev`，MPU6050.c 只调这个接口。

## 修改摘要

### 新增 API — `code/imu.h`

```c
uint8_t IMU_Init(void);                  // 完整初始化: 寄存器 + DMP 固件加载 + 自检
uint8_t IMU_Update(IMU_Data_t *data);    // 从 DMP FIFO 拉一包, 更新缓存
float   IMU_GetRoll(void);               // 缓存 getter (基于最近一次 Update)
float   IMU_GetPitch(void);
float   IMU_GetYaw(void);
int     IMU_GetTempC10(void);            // 温度 x10 (25.3°C -> 253, 避免浮点)
uint8_t IMU_IsPresent(void);             // WHO_AM_I == 0x68 ?
```

`IMU_Data_t` 一次给全（roll/pitch/yaw + 原始 gyro/accel），上层想要 dps/g 自己乘系数（±2000 dps → `/16.4f`，±2G → `/16384.0f`），封装里不引浮点表。

### 实现 — `code/imu.c`

只做搬运工：`IMU_Update` 内部 `Read_DMP()` 后把 MPU6050.c 的全局 `Roll/Pitch/Yaw/gyro[]/accel[]` 拷进本文件的 `static IMU_Data_t s_last`。这样上层完全看不到底层符号，重构底层不影响业务代码。

### 测试程序 — `test/imu_test.c/h`

`IMU_Test_Run()`：
1. 显示 "IMU DMP TEST / Checking..."
2. `IMU_IsPresent()` 失败 → 显示 "MPU6050 NG / check wiring" 死循环
3. 显示 "DMP loading... / please wait" → `IMU_Init()`（DMP 固件加载 + self-test，耗时约 1~2 s）
4. 显示 "Calibrating... / keep still"，200 次 `IMU_Update` 让 DMP 稳定
5. OLED 分 4 行：R / P / Y / T，每 80 ms 刷新一次

**OLED 浮点显示不用 sprintf**：手写 `OLED_ShowFloat_Fixed()`，格式固定 `[sign][III].[FF]` 8 字符（16 px 字体）。sprintf 会拖代码体积且踩 newlib 浮点，MSPM0G3507 上不划算。

### 集成

- `code/include.h` +1 行：`#include "imu.h"`
- `small_car.c` `main()` 从 `Motor_Test_Run()` 切到 `IMU_Test_Run()`
- Keil 工程：`code` 组 +imu.c/h，`test` 组 +imu_test.c/h

## 变更的文件

| 文件 | 动作 |
|------|------|
| `code/imu.h` | 新增 |
| `code/imu.c` | 新增 |
| `code/include.h` | +1 行 |
| `test/imu_test.h` | 新增 |
| `test/imu_test.c` | 新增 |
| `small_car.c` | 切到 IMU 测试 |
| `keil/small_car_LP_MSPM0G3507_nortos_keil.uvprojx` | 4 个 File 节点 |

`Hardware/` 下的 MPU6050/inv_mpu/bsp_* 全部**保持原样**，不动。

## 验证

Keil F7 编译；F8 烧录；OLED 应显示：
- 上电 ~2 s 内 "Checking..." → "DMP loading..." → "Calibrating..."
- 之后进入实时姿态画面
- 水平静止时 roll≈0.00, pitch≈0.00；yaw 有零偏 drift 是 DMP 正常表现（无磁力计校准）
- 温度大概 25~35 °C 之间（房间温度 + 芯片自热）

翻转板子 90°：roll/pitch 立刻跟到 ±90.00。

## 教训 / 后续注意

1. **上层业务只 include `code/imu.h`**，不要碰 `Hardware/MPU6050.h`、`inv_mpu.h`。API 层已经把姿态、原始 gyro/accel、温度、探活都覆盖了。
2. **`IMU_Update()` 要周期调**（建议 5~10 ms）。DMP FIFO 空时 `Read_DMP` 不更新，`s_last` 保持上次值，上层看到的姿态是"最新可信值"，不用自己判断新旧。
3. **`IMU_Init()` 会阻塞几秒**做 DMP 固件加载 + self-test。UI 上必须先给 OLED 提示，否则用户会以为死机。
4. **静止校准 1 s**：`IMU_Test_Run` 里的 200×5 ms 空 Update 是让 DMP 内部姿态从零/欧拉奇异位稳下来，产品代码里也照做。
5. **温度用 int 放大 10 倍**是刻意避免 float。`IMU_GetTempC10() == 253` 就是 25.3 °C，显示时手动插小数点。
6. **DMP yaw 会 drift**（无磁力计），别指望它绝对准；如果做循迹/平衡需要绝对朝向，得配磁力计或视觉修正。
7. **I2C 死锁自愈**：`bsp_iic.c` 的 `mpu6050_i2c_sda_unlock()` 会在超时时手动 clock SCL 100 次抢救 SDA 低电平死锁；这是 WHEELTEC 保留下来的应急路径，别删。
