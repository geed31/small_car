# 00 —— 项目初始化 & OLED 测试框架

**日期**：2026-07-11

## 背景

从 WHEELTEC C07A OLED 例程复制驱动代码到 `small_car` 项目，需要一个可复用的显示测试套件。

## 完成事项

### 目录结构

```
small_car/
├── small_car.c                # main
├── code/                      # 应用驱动
│   ├── include.h              # 统一 include 入口
│   ├── board.c/h              # printf 重定向 + delay
│   ├── oled.c/h               # SSD1306 128×64 软件 SPI
│   └── oledfont.h             # ASCII 字库 + 中文字库
├── test/                      # 测试套件
│   ├── oled_test.c/h
│   └── motor_test.c/h
├── ti/                        # DriverLib 源码副本
├── ti_msp_dl_config.c/h       # SysConfig 生成
├── Event.dot                  # SysConfig 生成
├── small_car.syscfg           # SysConfig 输入
├── keil/                      # Keil 工程
└── doc/                       # 开发日志（本目录）
```

### OLED 测试套件（`test/oled_test.c`）

11 个测试函数，通过 `OLED_Test_Run()` 一次跑完：

| 测试 | 内容 |
|------|------|
| Blink | 闪屏确认 OLED 工作 |
| Clear | 全黑→全白→清屏 |
| ShowString | 基础字符串多行显示 |
| ShowChar | 12x6 + 16x8 全部 ASCII 字库遍历 |
| ShowNumber | 数字 0~99 动态计数 |
| ShowChinese | 中文字库汉字 |
| DrawPoint | 棋盘格 + 对角线渐变 |
| DrawLine | 十字线 + 射线 + 大 X 边框 (Bresenham) |
| DrawRect | 同心矩形 + 进度条动画 |
| FillScreen | 左右/上下擦除动画 |
| ScrollText | 双向滚动文字横幅 |

## 踩过的坑

### `oledfont.h` 多次 include 导致符号重复定义

- **现象**：Keil linker `L6200E: Symbol Hzk16 multiply defined`
- **原因**：`oledfont.h` 里 `const` 数组没加 `static`，`oled.c` 和 `oled_test.c` 各 include 一次产生两份定义
- **修复**：只在 `oled.c` 里 include `oledfont.h`，测试文件只用 API 不直接访问字库

## 教训

- 头文件里定义数组必须 `static`，或者只在一处 include
- SysConfig 生成的 `ti_msp_dl_config.c/h` 严禁手改，改 `.syscfg` 后 Keil pre-build 会自动重生成
