# API 速查手册

> 所有 `code/` 下语义化 API 的入口。上层业务只 include 这些头文件，不碰 Hardware/ 底层。

## 目录

| 模块 | 头文件 | 功能 |
|------|--------|------|
| IMU 姿态 | `imu.h` | MPU6050 加速度+陀螺，互补滤波，零偏校准 |
| 电机驱动 | `motor.h` | TB6612 左右轮，方向矫正 |
| OLED 显示 | `oled.h` | SSD1306 128×64，字库/绘图 |
| 板级基础 | `board.h` | delay_ms/us，printf 重定向，SysTick |

---

## IMU (`code/imu.h`)

### 快速开始

```c
#include "imu.h"

int main(void) {
    SYSCFG_DL_init();
    OLED_Init();

    IMU_Init();              // 阻塞 ~1s, 板子必须静止放平

    while (1) {
        IMU_Data_t d;
        IMU_Update(&d);      // 5~10ms 周期, 更新姿态
        delay_ms(5);
    }
}
```

### API 列表

| 函数 | 返回值 | 说明 | ISR 可调？ |
|------|--------|------|-----------|
| `IMU_Init()` | `0`=成功, `1`=WHO_AM_I 失败 | 初始化+零偏校准,阻塞~1s,**启动时板子必须静止** | ❌ |
| `IMU_Update(&data)` | `1`=有数据 | 读 14 字节寄存器,互补滤波,存到 data。传 NULL 只更新缓存 | ❌ |
| `IMU_GetRoll()` | float, ° | 横滚角 [-180,180] | ✅ |
| `IMU_GetPitch()` | float, ° | 俯仰角 [-90,90] | ✅ |
| `IMU_GetYaw()` | float, ° | 偏航角 [-180,180] 零偏校准后漂移 ~0.05°/s | ✅ |
| `IMU_GetTempC10()` | int, x10 | 温度 253=25.3°C | ✅ |
| `IMU_ResetYaw()` | void | yaw 清零,当前朝向设为 0° | ✅ |
| `IMU_ResetAll()` | void | roll/pitch/yaw 全部清零 | ✅ |
| `IMU_IsPresent()` | 0/1 | MPU6050 是否在位 | ❌ |

### IMU_Data_t 字段

```c
typedef struct {
    float roll;   // °        互补滤波
    float pitch;  // °        互补滤波
    float yaw;    // °        陀螺积分 (无磁力计,会漂)
    short gx,gy,gz; // LSB  角速度  ±2000dps, dps = raw / 16.384
    short ax,ay,az; // LSB  加速度  ±2G,     g   = raw / 16384.0
} IMU_Data_t;
```

### 注意事项

- **启动校准**：`IMU_Init()` 每次上电做 500 次陀螺零偏采样，板子放桌面保持静止 ~1s
- **yaw 漂移**：校准后 ~0.05°/s，几分钟内可用。需要绝对航向→加磁力计
- **dt 自适应**：内部用 SysTick 计时，循环周期不固定也没关系
- **ISR 规则**：`IMU_Update` 不能在 ISR 调（阻塞 I2C 约 1ms）；`IMU_GetXxx` 可以
- **安装方向**：默认 Z 轴垂直板面朝上。旋转姿态时 roll/pitch 有效范围见规格书
- **互补滤波**：系数 0.98/0.02（加速度权重 2%），静态准确，动态有滞后但不积累误差

### 常见用法

**持续读取姿态**（主循环模式）
```c
while (1) {
    IMU_Data_t imu;
    IMU_Update(&imu);
    // 用 imu.roll / imu.pitch / imu.yaw ...
    delay_ms(5);
}
```

**ISR 只取缓存值**
```c
void TIMER_IRQHandler(void) {
    float y = IMU_GetYaw();  // 几十个 CPU 周期, 安全
    // ... 控制逻辑 ...
}
```

**测量相对转弯角度**
```c
IMU_ResetYaw();   // 当前朝向=0
while (1) {
    IMU_Update(NULL);
    float turned = IMU_GetYaw();  // 从复位开始累积的角度
    delay_ms(5);
}
```

---

## 电机 (`code/motor.h`)

### API

| 函数 | 说明 |
|------|------|
| `Motor_Set(left, right)` | 左右轮 PWM, +前进 -后退, 范围[-7000,7000] |
| `Motor_SetLeft(pwm)` | 仅左轮 |
| `Motor_SetRight(pwm)` | 仅右轮 |
| `Motor_Stop()` | 立即刹车（方向脚全清 + PWM=0） |

### 映射

- **A 通道 (PA14/PA13/PB2)** = 右轮
- **B 通道 (PA16/PA17/PB3)** = 左轮
- 内部已做方向矫正：`+PWM = 前进`

### 注意事项

- **不要直接调 `Set_PWM(pwmA, pwmB)`** —— 那是底层 A/B 语义，没做方向矫正
- 停止一律用 `Motor_Stop()`，不要传 0 给 `Motor_Set`
- 测试前抬起小车悬空

---

## OLED (`code/oled.h`)

### 绘图 API

| 函数 | 说明 |
|------|------|
| `OLED_Clear()` | 清空帧缓冲 |
| `OLED_Refresh_Gram()` | 帧缓冲推送到屏幕（128×8 字节） |
| `OLED_DrawPoint(x, y, 0/1)` | 画点 |
| `OLED_ShowChar(x, y, ch, 12\|16, mode)` | 字符 (12px 或 16px 字体) |
| `OLED_ShowNumber(x, y, num, len, size)` | 数字 |
| `OLED_ShowString(x, y, str)` | 字符串 (16px) |
| `OLED_ShowCHinese(x, y, idx, w, h)` | 中文 (Hzk16[] 索引) |

### 注意事项

- 所有绘图操作只改帧缓冲, **必须**调 `OLED_Refresh_Gram()` 才上屏
- 尺寸: 128×64 像素, 16px 字体每行 8 字符
- 浮点数显示不用 `sprintf`（代码体积大）, 参考 `imu_test.c` 里的 `show_fixed` 实现

---

## 板级 (`code/board.h`)

| 函数 | 说明 |
|------|------|
| `delay_ms(ms)` | 毫秒阻塞延迟。连续调用上限 ~209ms,更长需链式调用 |
| `delay_us(us)` | 微秒阻塞延迟 (上限 ~209ms) |
| `Systick_getTick()` | 读 SysTick 24位向下计数器 (80MHz) |
| `printf(...)` | 重定向到 UART0 (PA10 TX, 115200 bps) |

### 注意事项

- `delay_ms` 内部 `for(i=0;i<1000;i++) delay_us(ms)`, ms>209 会溢出（SysTick 24 位限制）
- `printf` 依赖 `bsp_printf.c` 里的 `fputc` 重定向

---

## 不推荐直接用的

| 文件 | 原因 |
|------|------|
| `Hardware/MPU6050.h` | 底层寄存器接口，用 `imu.h` |
| `Hardware/inv_mpu.h` | DMP 已禁用 |
| `Hardware/bsp_iic.c` | I2C 驱动内部实现 |
| `ti_msp_dl_config.h` | SysConfig 生成，不要手改 |

---

## 开发笔记

- **添加新驱动**：文件放 `code/`，测试放 `test/`，头文件加入 `code/include.h`
- **SysConfig 改动**：编辑 `.syscfg` 后用 Keil F7 自动重新生成；如果不生效，删 `ti_msp_dl_config.c/h` 再编译
- **写日志**：调试/开发完成后在 `doc/` 新增 `NN-slug.md` 并更新 `doc/README.md` 索引
- **API 更新**：头文件接口变化时同步更新本手册
