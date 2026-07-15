/* ================================================================
 * track_test.c - 8路循迹模块 OLED 实时显示测试
 *
 * 显示布局 (128x64):
 *   Row 0: "Track 1-8"
 *   Row 1: "CH:12345678"
 *   Row 2: "ST:00000000" (实时更新)
 *   Row 3: "ALL:0xNN"
 * ================================================================ */

#include "track_test.h"

/* 单字符 0/1 转 ASCII */
static uint8_t bit_char(uint8_t b)
{
    return (b & 1) ? '1' : '0';
}

/* hex 字符 0-F */
static uint8_t hex_char(uint8_t nibble)
{
    nibble &= 0x0F;
    return (nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10);
}

void Track_Test_Run(void)
{
    uint8_t last_all = 0xFF;  /* 上次读值, 避免无变化时刷屏 */

    Track_Init();

    /* 固定标签 */
    OLED_Clear();
    OLED_ShowString(0,  0, (const uint8_t *)"Track 1-8");
    OLED_ShowString(0, 16, (const uint8_t *)"CH:12345678");
    OLED_ShowString(0, 32, (const uint8_t *)"ST:");
    OLED_ShowString(0, 48, (const uint8_t *)"ALL:0x");
    OLED_Refresh_Gram();

    while (1) {
        uint8_t i, all;
        uint8_t x;

        all = Track_ReadAll();
        if (all == last_all) {
            delay_ms(20);
            continue;  /* 无变化不刷 */
        }
        last_all = all;

        /* 逐位显示 ST: 行 (8 个 0/1, size=12, 每字符 6px 宽) */
        x = 24;  /* "ST:" = 3*8=24px 用 size16 */
        for (i = 0; i < 8; i++) {
            uint8_t bit = (all >> i) & 1;
            OLED_ShowChar(x, 32, bit_char(bit), 12, 1);
            x += 6;
        }

        /* 16进制汇总值 */
        OLED_ShowChar(48, 48, hex_char(all >> 4), 12, 1);
        OLED_ShowChar(54, 48, hex_char(all & 0x0F), 12, 1);

        OLED_Refresh_Gram();
        delay_ms(20);
    }
}
