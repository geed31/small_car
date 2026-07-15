# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## ⚠️ 开发前必读

**开始任何开发/调试任务前，先读取 `doc/` 目录下的所有开发日志**：

1. `doc/README.md` —— 日志索引
2. `doc/00-*.md` `doc/01-*.md` `doc/02-*.md` …… —— 按编号顺序读

这些日志记录了每次调试的**根因、修复、教训**，很多问题（时钟配错、语义化 API 反向、Stop bug 等）已经踩过坑并沉淀了结论。读过日志再动手，能避免重复排查。

**完成一次可复现的调试/开发后，在 `doc/` 下新增一份日志**（命名 `NN-slug.md`，NN 递增）并在 `doc/README.md` 索引里追加一行，格式见 `doc/README.md` 里的"记录规范"。

## Project Overview

Bare-metal firmware for a small car built on the **TI MSPM0G3507** (Cortex-M0+, LP-MSPM0G3507 target) using the WHEELTEC C07A core board on an S28A base board. Uses the MSPM0 SDK 2.02.00.05 DriverLib, no RTOS. Toolchain is **Keil MDK-ARM (ArmClang V6.16)** with **SysConfig** for peripheral/pin/clock configuration.

Board resource mapping is documented in `3.C07A搭配S28A底板资源分配表25.7.29.pdf` at the repo root — consult it before assigning new pins.

## Build

Open `keil/small_car_LP_MSPM0G3507_nortos_keil.uvprojx` in Keil µVision → Rebuild (F7). No CLI build.

Keil's "Before Build" step runs `../../tools/keil/syscfg.bat '<projPath>' small_car.syscfg`, which invokes `C:\ti\sysconfig_1.21.1\sysconfig_cli.bat` to regenerate `ti_msp_dl_config.c/h` and `Event.dot` **from `small_car.syscfg`**. Never hand-edit those generated files — edit the `.syscfg` and rebuild.

Flash/debug: Keil's F8 (via CMSIS-DAP/XDS-110 SWD on PA19/PA20).

## Architecture

### Boot & clock (critical — historic failure point)

`main()` in `small_car.c` calls `SYSCFG_DL_init()` first, then peripheral drivers. Time base is a hand-rolled `delay_us`/`delay_ms` in `code/board.c` that reads the 24-bit `SysTick->VAL` counter directly. It assumes `SysTickFre = 80 MHz`.

**The C07A board has no external HFXT crystal**. `small_car.syscfg` must keep the PLL sourced from **SYSOSC** (not HFCLK), matching the WHEELTEC OLED reference:
- PLL ref: `SYSOSC`, QDIV=5, PDIV=2, MCLK from `SYSPLL2X`
- SYSTICK: `systickEnable = true`, period `80000` (1 ms)

Reverting these to HFCLK-based clocking breaks `delay_ms`, which silently breaks the OLED reset sequence in `OLED_Init()` — the board appears "dead" with no display.

`delay_ms(ms)` has a quirky implementation: `for(i=0;i<1000;i++) delay_us(ms)`. It works correctly for `ms ≤ 209` (SysTick 24-bit rollover limit ≈ 209 ms at 80 MHz); larger values silently clamp. Chain calls for longer delays.

### Layered directory layout

- `small_car.c` — `main()` entry only. Currently runs `OLED_Test_Run()` / `Motor_Test_Run()`.
- `code/` — application drivers included via `include.h` (`oled.{c,h}`, `oledfont.h`, `board.{c,h}`, `motor.{c,h}`, `encoder.{c,h}`). `board.c` also owns `printf` retargeting to `UART_0_INST`.
- `test/{oled,motor}_test.{c,h}` — self-contained hardware verification suites. Header includes drivers via `../code/`.
- `ti/` — copy of the DriverLib source for the peripherals actually used (dl_gpio, dl_uart, dl_timer, dl_sysctl…). Not the full SDK.
- `ti_msp_dl_config.{c,h}`, `Event.dot`, `small_car.syscfg` — SysConfig I/O. All generated except `.syscfg`.
- `keil/` — Keil project + build artifacts (`Objects/*.axf,.hex`).
- `doc/` — 每次调试后的开发日志（必读，见文件顶部）。

### OLED driver (SPI-like bit-bang, 4-wire mode)

`code/oled.c` implements SSD1306 128×64 as software SPI over four GPIOs — **not** hardware SPI:

| Signal | Pin | Macro |
|--------|-----|-------|
| RST | PB14 | `OLED_RST_PIN_RST_PIN` |
| DC  | PB15 | `OLED_DC_PIN_DC_PIN` |
| SCL | PA28 | `OLED_SCL_PIN_SCL_PIN` |
| SDA | PA31 | `OLED_SDA_PIN_SDA_PIN` |

Rendering goes through a **framebuffer** `OLED_GRAM[128][8]` (declared in `oled.c`, `extern` in `oled.h`). Draw APIs mutate the framebuffer; nothing appears on screen until `OLED_Refresh_Gram()` walks it out over bit-bang SPI. To animate cheaply, `memset(OLED_GRAM, 0, sizeof(OLED_GRAM))` between frames instead of `OLED_Clear()` (which auto-refreshes and flickers).

Text APIs come in two fonts: `size==12` uses `oled_asc2_1206`, otherwise `oled_asc2_1608`. Chinese uses index-based `Hzk16[]` in `oledfont.h`; the caller passes the array row number, not a code point. **`oledfont.h` defines `const` arrays without `static`** — including it from more than one translation unit produces multiply-defined-symbol linker errors. Only `oled.c` includes it.

### Motor driver (`code/motor.c`)

TB6612-style H-bridge driver on TIMG6 PWM + direction GPIOs:

| Motor | Direction pins | PWM |
|-------|----------------|-----|
| A (右轮 right wheel) | AIN1=PA14, AIN2=PA13 | PB2  (TIMG6.C0) |
| B (左轮 left wheel)  | BIN1=PA16, BIN2=PA17 | PB3  (TIMG6.C1) |

**Only use the semantic API** — 不要直接调 `Set_PWM(pwmA, pwmB)`（那是原厂 A/B 语义，与左右不一致且没有方向矫正）：

```c
Motor_Set(left_pwm, right_pwm);   // +PWM = 前进, -PWM = 后退
Motor_SetLeft(pwm);
Motor_SetRight(pwm);
Motor_Stop();                     // 真正停下, 别用 Motor_Set(0,0)
```

A↔B/左↔右 映射与前后方向都在 `Motor_Set/SetLeft/SetRight` 里矫正好了（内部用 `Set_PWM(-right, -left)`）。若换电机接线导致方向变化，只改这三个函数里的正负号即可。

历史坑：原 `Set_PWM` 在 `pwm==0` 时会拉高一个方向脚导致停不下来 —— 见 `doc/02-motor-driver-mapping.md`。

### IMU (MPU6050 + DMP) driver (`code/imu.c`, wraps `Hardware/`)

MPU6050 挂在 I2C_0 硬件 I2C 上 (PA0=SDA, PA1=SCL, 400 kHz)。原始 WHEELTEC 代码放在 `Hardware/` (MPU6050.c / inv_mpu.c / inv_mpu_dmp_motion_driver.c / bsp_iic.c / bsp_siic.c / bsp_systick.c / dmpKey.h / dmpmap.h), **不直接对外**。上层只用 `code/imu.h` 的语义化 API：

```c
IMU_Init();                 // 阻塞 1~2s (DMP 固件加载 + self-test), UI 先给提示
IMU_Update(&data);          // 5~10 ms 周期调, 拉 DMP FIFO 更新缓存
float r = IMU_GetRoll();    // 上次 Update 的 roll/pitch/yaw (deg)
int   t = IMU_GetTempC10(); // 温度 x10 (253 = 25.3°C, 避免浮点)
IMU_IsPresent();            // WHO_AM_I == 0x68 探活
```

`IMU_Data_t` 一次给全 (roll/pitch/yaw + 原始 gyro/accel LSB)。要 dps 用 `raw/16.4f` (±2000 dps 量程), 要 g 用 `raw/16384.0f` (±2G)。

**不要 include `Hardware/MPU6050.h` 或 `inv_mpu.h`** — 那是底层实现细节, 变化时不影响上层代码。

坑：DMP yaw 会 drift (无磁力计)，别指望绝对朝向；OLED 显示浮点时用手写的定长 `[sign][III].[FF]` 而不是 `sprintf` (代码体积 + newlib float 不划算)。完整背景见 `doc/03-mpu6050-imu-wrapper.md`。

### 8路循迹模块 (`code/track.c`)

CD4051-style 8 选 1 模拟开关，3 根地址线 AD2/AD1/AD0 选通 CH1-CH8（000=CH1, 111=CH8），RECEIVE 输出当前通道状态。

| 信号 | 引脚 | 方向 | 宏 |
|------|------|------|-----|
| AD0 | PA8 | Output | `Track_AD0_PIN` |
| AD1 | PA9 | Output | `Track_AD1_PIN` |
| AD2 | PA27 | Output | `Track_AD2_PIN` |
| RECEIVE | PA24 | Input | `Track_RECEIVE_PIN` |

全部在 PORTA (`Track_PORT` = `GPIOA`)。

```c
Track_Init();                  // 地址线清零 (选中 CH1)
uint8_t val = Track_Read(ch);  // ch=1..8, 选通 → 读 RECEIVE → 返回 0/1
uint8_t all = Track_ReadAll(); // 读全部 8 路, bit[0]=CH1 .. bit[7]=CH8
```

实测：**黑线=1，白底/亮=0**。

测试程序 `test/track_test.c`：`Track_Test_Run()` OLED 四行显示（标题/通道号/实时状态 8 位 0-1/hex 汇总），20Hz 刷新，无变化不刷屏。

## Working with SysConfig

Edit `small_car.syscfg` via the SysConfig GUI (or the CLI at `C:\ti\sysconfig_1.21.1\sysconfig_cli.bat`). Save, then rebuild in Keil — the pre-build hook regenerates `ti_msp_dl_config.*`. If a rebuild seems to have stale pin config, delete `ti_msp_dl_config.c/h` and rebuild to force regeneration.

## Repo etiquette

Generated code (`ti_msp_dl_config.c/h`, `Event.dot`) and build artifacts (`keil/Objects/`, `keil/*.map`, `*.uvguix.*`) are tracked but should not be hand-edited. If build is failing after a pull, first check `.syscfg` diffs before assuming source changes.

**每次实质性调试或功能完成后，向 `doc/` 追加一份日志并更新 `doc/README.md` 索引 —— 见文件顶部的"开发前必读"章节。**
