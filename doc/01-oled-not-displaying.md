# 01 —— OLED 完全不显示

**日期**：2026-07-11
**关键词**：时钟、PLL、HFCLK、SYSOSC、SysConfig、delay_ms、OLED_Init

## 问题

从 WHEELTEC C07A 例程复制过来的 OLED 驱动代码，编译烧录后屏幕黑屏，一片显示都没有。串口能收到 `printf("OLED_Init_OK!")`，但 OLED 屏无任何反应（既不亮也不显示雪花）。

## 排查过程

1. **对比驱动代码** —— `oled.c` / `oled.h` / `oledfont.h` / `board.c/h` 与工作例程 (`WHEELTEC_C07A_OLED`) 逐字节相同 ✓
2. **对比引脚配置** —— `.syscfg` 里 OLED 引脚定义相同（RST=PB14, DC=PB15, SCL=PA28, SDA=PA31）✓
3. **对比 `ti_msp_dl_config.c`** —— 发现 **`SYSCFG_DL_SYSCTL_init()` 时钟配置完全不同**：

| 项 | 工作例程 (WHEELTEC) | 当前项目（错误） |
|----|--------------------|----------------|
| PLL 参考源 | **SYSOSC**（内部 32MHz） | **HFCLK**（外部 40MHz 晶振） |
| HFXT 启用 | 未启用 | 启用 (`HFXTStartup=100`, `HFCLKMonitor=true`) |
| PLL QDIV × PDIV | 5 × 2 | 4 × 1 |
| MCLK 来源 | SYSPLL2X | SYSPLL0 |
| SYSTICK enable | true | 未启用 |

4. **硬件核实** —— C07A 核心板**没有焊接外部晶振**，PA5/PA6 悬空

## 根因

SysConfig 里 PLL 配的是 HFCLK (40MHz 外部晶振)，但板子上没有晶振。HFXT 启动失败/超时，系统时钟切换过程中挂死或跑在错误频率，导致：

- `delay_ms(120)` 时序完全错乱（实际远短于 120ms）
- `OLED_Init()` 里的 RST 复位时序不足 → OLED 内部状态机没被正确复位
- 后续 SSD1306 命令序列失效 → 屏幕空白

同时 `SYSTICK.systickEnable` 没打开，`DL_SYSTICK_enable()` 从未调用，`delay_us` 读的 `SysTick->VAL` 一直是 0。

## 修复

改 `small_car.syscfg`：

```js
// 时钟树
const divider7        = system.clockTree["PLL_PDIV"];
divider7.divideValue  = 2;

const multiplier2         = system.clockTree["PLL_QDIV"];
multiplier2.multiplyValue = 5;

const mux8       = system.clockTree["HSCLKMUX"];
mux8.inputSelect = "HSCLKMUX_SYSPLL2X";

// 删除 HFXT 模块 或者不再引用

// SysTick 加 enable
SYSTICK.periodEnable  = true;
SYSTICK.systickEnable = true;
SYSTICK.period        = 80000;
```

Keil rebuild 后，`ti_msp_dl_config.c` 自动重新生成，`SYSCFG_DL_SYSCTL_init()` 变成用 SYSOSC，`SYSCFG_DL_SYSTICK_init()` 里出现 `DL_SYSTICK_enable()` 调用。

## 验证

烧录后 OLED 正常显示 "HELLO WHEELTEC" 等测试内容。

## 教训 —— 后续排查 OLED / 时钟问题的顺序

如果 OLED 又不显示了，**先按这个顺序查**：

1. **`ti_msp_dl_config.c` 里 PLL 参考源必须是 `DL_SYSCTL_SYSPLL_REF_SYSOSC`**，不是 HFCLK
2. **`SYSCFG_DL_SYSTICK_init` 末尾必须有 `DL_SYSTICK_enable()`**
3. **`.syscfg` 里不要引用 `system.clockTree["HFXT"]`**（板子没晶振）
4. `delay_ms(120)` 用示波器量应该确实是 120ms 左右
5. 用万用表量 PB14/PB15/PA28/PA31 是否有电平跳变
6. 检查 OLED 模块 VCC/GND 是否 3.3V

`delay_ms` 有另一个"特性"：内部循环 `for(i=0;i<1000) delay_us(ms)`，`ms > 209` 时 SysTick 24 位会溢出被 clamp，实际延时不会超过 ~209ms。要更长时间就多次调用。
