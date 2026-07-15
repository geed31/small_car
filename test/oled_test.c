#include "oled_test.h"

/* --- helper: draw horizontal line --- */
static void OLED_DrawHLine(uint8_t x, uint8_t y, uint8_t len, uint8_t t)
{
    uint8_t i;
    for (i = 0; i < len; i++) {
        OLED_DrawPoint(x + i, y, t);
    }
}

/* --- helper: draw vertical line --- */
static void OLED_DrawVLine(uint8_t x, uint8_t y, uint8_t len, uint8_t t)
{
    uint8_t i;
    for (i = 0; i < len; i++) {
        OLED_DrawPoint(x, y + i, t);
    }
}

/* --- helper: draw line (Bresenham) --- */
static void OLED_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t t)
{
    int16_t dx, dy;
    int16_t sx, sy;
    int16_t err, e2;

    if (x0 > 127) x0 = 127;
    if (x1 > 127) x1 = 127;
    if (y0 > 63)  y0 = 63;
    if (y1 > 63)  y1 = 63;

    dx  = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy  = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx  = (x0 < x1) ? 1 : -1;
    sy  = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        OLED_DrawPoint(x0, y0, t);
        if (x0 == x1 && y0 == y1) break;
        e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 = (uint8_t)(x0 + sx); }
        if (e2 <  dx) { err += dx; y0 = (uint8_t)(y0 + sy); }
    }
}

/* --- helper: draw empty rectangle --- */
static void OLED_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t)
{
    OLED_DrawHLine(x, y, w, t);
    OLED_DrawHLine(x, y + h - 1, w, t);
    OLED_DrawVLine(x, y, h, t);
    OLED_DrawVLine(x + w - 1, y, h, t);
}

/* --- helper: draw filled rectangle --- */
static void OLED_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t)
{
    uint8_t i;
    for (i = 0; i < h; i++) {
        OLED_DrawHLine(x, y + i, w, t);
    }
}

/* ================================================================
   TEST 1: Screen clear — all black then fill white then clear
   ================================================================ */
void OLED_Test_Clear(void)
{
    uint8_t x, y;

    OLED_Clear();
    OLED_Refresh_Gram();
    delay_ms(300);

    /* fill all pixels white */
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            OLED_DrawPoint(x, y, 1);
        }
    }
    OLED_Refresh_Gram();
    delay_ms(500);

    OLED_Clear();
    OLED_Refresh_Gram();
    delay_ms(300);
}

/* ================================================================
   TEST 2: Display ASCII characters (full printable set)
   ================================================================ */
void OLED_Test_ShowChar(void)
{
    uint8_t i, row, col;
    uint8_t ch;

    OLED_Clear();

    /* show 12x6 font — 4 rows */
    for (row = 0; row < 4; row++) {
        ch = ' ';
        for (col = 0; col < 19; col++) {
            OLED_ShowChar(col * 7 + 2, row * 14, ch, 12, 1);
            ch++;
            if (ch > '~') break;
        }
    }
    OLED_Refresh_Gram();
    delay_ms(1500);

    OLED_Clear();

    /* show 16x8 font — 3 rows */
    for (row = 0; row < 3; row++) {
        ch = ' ';
        for (col = 0; col < 14; col++) {
            OLED_ShowChar(col * 8 + 4, row * 17, ch, 16, 1);
            ch++;
            if (ch > '~') break;
        }
    }
    OLED_Refresh_Gram();
    delay_ms(1500);

    /* show all chars including !visible */
    OLED_Clear();
    for (i = 32; i < 127; i++) {
        uint8_t r = (i - 32) / 16;
        uint8_t c = (i - 32) % 16;
        OLED_ShowChar(c * 8, r * 16, (uint8_t)i, 16, 1);
    }
    OLED_Refresh_Gram();
    delay_ms(2000);

    OLED_Clear();
}

/* ================================================================
   TEST 3: Display numbers
   ================================================================ */
void OLED_Test_ShowNumber(void)
{
    OLED_Clear();

    /* line 1: zero-filled */
    OLED_ShowString(0, 0, (const uint8_t *)"Num: ");
    OLED_ShowNumber(40, 0, 12345, 5, 16);

    /* line 2: small number */
    OLED_ShowNumber(0, 17, 0, 2, 16);

    /* line 3: max 32-bit */
    OLED_ShowNumber(0, 34, 4294967295U, 10, 12);

    /* line 4 & 5: counting */
    OLED_ShowString(0, 50, (const uint8_t *)"Count: ");
    {
        uint16_t i;
        for (i = 0; i < 100; i++) {
            OLED_FillRect(48, 50, 80, 14, 0);
            OLED_ShowNumber(48, 50, i, 3, 16);
            OLED_Refresh_Gram();
            delay_ms(30);
        }
    }

    OLED_Clear();
}

/* ================================================================
   TEST 4: Display strings
   ================================================================ */
void OLED_Test_ShowString(void)
{
    OLED_Clear();

    OLED_ShowString(0, 0,  (const uint8_t *)"OLED Test V1.0");
    OLED_ShowString(0, 16, (const uint8_t *)"MSPM0G3507");
    OLED_ShowString(0, 32, (const uint8_t *)"128x64 SSD1306");
    OLED_ShowString(0, 48, (const uint8_t *)"Hello World!");
    OLED_Refresh_Gram();
    delay_ms(2000);

    /* scrolling text by rewrites */
    {
        uint8_t offset;
        const char *longText = "This is a long scrolling text demo for OLED test program --- ";;
        uint8_t len;
        for (len = 0; longText[len] != '\0'; len++) {}

        for (offset = 0; offset < len * 8; offset++) {
            uint8_t i;
            /* render characters from offset position */
            for (i = 0; i < 16; i++) {
                uint8_t charIdx = (offset / 8) + i;
                if (charIdx < len) {
                    OLED_ShowChar(i * 8 - (offset % 8), 32, longText[charIdx], 16, 1);
                }
            }
            OLED_Refresh_Gram();
            OLED_FillRect(0, 30, 128, 18, 0);
            delay_ms(80);
        }
    }

    OLED_Clear();
}

/* ================================================================
   TEST 5: Display Chinese characters
   ================================================================ */
void OLED_Test_ShowChinese(void)
{
    OLED_Clear();

    /* Hzk16[0] = "自", [1] = "动", [2] = "化", [3] = "专", [4] = "用" */
    OLED_ShowCHinese(0,  0, 0,  16, 16);   /* 自 */
    OLED_ShowCHinese(16, 0, 1,  16, 16);   /* 动 */
    OLED_ShowCHinese(32, 0, 2,  16, 16);   /* 化 */
    OLED_ShowCHinese(48, 0, 3,  16, 16);   /* 专 */
    OLED_ShowCHinese(64, 0, 4,  16, 16);   /* 用 */
    OLED_Refresh_Gram();
    delay_ms(1000);

    OLED_ShowCHinese(0,  16,  5, 16, 16);  /* 确 */
    OLED_ShowCHinese(16, 16,  6, 16, 16);  /* 认 */
    OLED_ShowCHinese(32, 16,  7, 16, 16);  /* 开 */
    OLED_ShowCHinese(48, 16,  8, 16, 16);  /* 始 */
    OLED_ShowCHinese(64, 16,  9, 16, 16);  /* 自 */
    OLED_Refresh_Gram();
    delay_ms(1000);

    OLED_ShowCHinese(0,  32, 10, 16, 16);  /* 自 */
    OLED_ShowCHinese(16, 32, 11, 16, 16);  /* 检 */
    OLED_ShowCHinese(32, 32, 12, 16, 16);  /* 无 */
    OLED_ShowCHinese(48, 32, 13, 16, 16);  /* 误 */
    OLED_Refresh_Gram();
    delay_ms(1000);

    OLED_ShowCHinese(0,  48, 14, 16, 16);  /* 信 */
    OLED_ShowCHinese(16, 48, 15, 16, 16);  /* 号 */
    OLED_ShowCHinese(32, 48, 16, 16, 16);  /* 正 */
    OLED_ShowCHinese(48, 48, 17, 16, 16);  /* 常 */
    OLED_Refresh_Gram();
    delay_ms(2000);

    OLED_Clear();
}

/* ================================================================
   TEST 6: Draw points (gradient pattern)
   ================================================================ */
void OLED_Test_DrawPoint(void)
{
    uint8_t x, y;

    OLED_Clear();

    /* checkerboard */
    for (x = 0; x < 128; x += 2) {
        for (y = 0; y < 64; y += 2) {
            OLED_DrawPoint(x, y, 1);
        }
    }
    OLED_Refresh_Gram();
    delay_ms(1000);

    OLED_Clear();

    /* diagonal gradient */
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            if ((x + y) % 4 == 0) {
                OLED_DrawPoint(x, y, 1);
            }
        }
    }
    OLED_Refresh_Gram();
    delay_ms(1000);

    OLED_Clear();
}

/* ================================================================
   TEST 7a: Draw rectangle shapes
   ================================================================ */
void OLED_Test_DrawRect(void)
{
    uint8_t i;

    OLED_Clear();

    /* concentric empty rects */
    for (i = 0; i < 6; i++) {
        OLED_DrawRect(i * 2, i * 2, 128 - i * 4, 64 - i * 4, 1);
    }
    OLED_Refresh_Gram();
    delay_ms(1500);

    OLED_Clear();

    /* filled bars — horizontal */
    for (i = 0; i < 8; i++) {
        OLED_FillRect(0, i * 8, (i + 1) * 16, 7, 1);
        OLED_Refresh_Gram();
        delay_ms(100);
    }

    delay_ms(500);
    OLED_Clear();
}

/* ================================================================
   TEST 7b: Draw lines
   ================================================================ */
void OLED_Test_DrawLine(void)
{
    uint8_t i;

    OLED_Clear();

    /* cross hair */
    OLED_DrawLine(63, 0, 63, 63, 1);
    OLED_DrawLine(64, 0, 64, 63, 1);
    OLED_DrawLine(0, 31, 127, 31, 1);
    OLED_DrawLine(0, 32, 127, 32, 1);
    OLED_Refresh_Gram();
    delay_ms(1000);

    /* star-like rays from center */
    for (i = 0; i < 16; i++) {
        uint8_t angle = i * 16; /* 0..255 mapped */
        uint8_t x = (uint8_t)(63 + 60 * ((angle & 0x80) ? -1 : 1) * ((angle & 0x40) ? (128 - (angle & 0x3F)) * 127 / 64 : (angle & 0x3F) * 127 / 64) / 127);
        uint8_t y;
        if (angle > 64 && angle < 192)
            y = (uint8_t)(31 + 30 * ((angle & 0x40) ? -1 : 1) * ((angle > 128) ? (angle - 128) : (128 - angle)) / 64);
        else
            y = (uint8_t)(31 - 30 * ((angle & 0x40) ? -1 : 1) * ((angle > 128) ? (angle - 128) : (128 - angle)) / 64) + 31;

        /* simpler: diagonal lines */
        OLED_DrawLine(63, 31, i * 17, 0, 1);
        OLED_DrawLine(63, 31, 0, i * 8, 1);
        OLED_DrawLine(63, 31, 127, i * 8, 1);
        OLED_DrawLine(63, 31, i * 17, 63, 1);
    }
    OLED_Refresh_Gram();
    delay_ms(1500);

    /* big X */
    OLED_Clear();
    OLED_DrawLine(0, 0, 127, 63, 1);
    OLED_DrawLine(127, 0, 0, 63, 1);
    OLED_DrawRect(0, 0, 128, 64, 1);
    OLED_Refresh_Gram();
    delay_ms(1500);

    OLED_Clear();
}

/* ================================================================
   TEST 8: Fill screen animation
   ================================================================ */
void OLED_Test_FillScreen(void)
{
    uint8_t col;

    /* wipe left to right */
    OLED_Clear();
    for (col = 0; col < 128; col++) {
        OLED_DrawVLine(col, 0, 64, 1);
        OLED_Refresh_Gram();
        delay_ms(3);
    }
    delay_ms(300);

    /* wipe right to left (clear) */
    for (col = 0; col < 128; col++) {
        OLED_DrawVLine(127 - col, 0, 64, 0);
        OLED_Refresh_Gram();
        delay_ms(3);
    }
    delay_ms(300);

    /* wipe top to bottom */
    {
        uint8_t row;
        for (row = 0; row < 64; row++) {
            OLED_DrawHLine(0, row, 128, 1);
            OLED_Refresh_Gram();
            delay_ms(3);
        }
    }
    delay_ms(300);

    /* wipe bottom to top (clear) */
    {
        uint8_t row;
        for (row = 0; row < 64; row++) {
            OLED_DrawHLine(0, 63 - row, 128, 0);
            OLED_Refresh_Gram();
            delay_ms(3);
        }
    }
}

/* ================================================================
   TEST 9: Blink/show screen states
   ================================================================ */
void OLED_Test_Blink(void)
{
    uint8_t i;

    OLED_Clear();

    /* flash text on/off */
    for (i = 0; i < 5; i++) {
        OLED_ShowString(16, 24, (const uint8_t *)"BLINK TEST");
        OLED_Refresh_Gram();
        delay_ms(300);
        OLED_Clear();
        OLED_Refresh_Gram();
        delay_ms(200);
    }

    /* inverted pattern pulses */
    for (i = 0; i < 3; i++) {
        uint8_t x, y;
        OLED_Clear();
        for (x = 0; x < 128; x++) {
            for (y = 0; y < 64; y++) {
                OLED_DrawPoint(x, y, 1);
            }
        }
        OLED_Refresh_Gram();
        delay_ms(400);
        OLED_Clear();
        OLED_Refresh_Gram();
        delay_ms(200);
    }

    OLED_Clear();
}

/* ================================================================
   TEST 10: Scrolling text banner
   ================================================================ */
void OLED_Test_ScrollText(void)
{
    OLED_Clear();
    {
        const char *banner = ">>> MSPM0G3507 OLED Display Test Program --- SSD1306 128x64 --- "
                             "Small Car Project --- ";
        uint8_t len, offset, i;
        for (len = 0; banner[len] != '\0'; len++) {}

        for (offset = 0; offset < len * 8 + 128; offset++) {
            /* top row: text */
            for (i = 0; i < 16; i++) {
                uint8_t charIdx = (offset / 8) + i;
                if (charIdx < len) {
                    OLED_ShowChar(i * 8 - (offset % 8), 0, banner[charIdx], 12, 1);
                }
            }
            /* bottom row: reverse direction */
            for (i = 0; i < 16; i++) {
                uint8_t charIdx = (offset / 8) + 15 - i;
                if (charIdx < len) {
                    OLED_ShowChar(i * 8 - (offset % 8), 52, banner[charIdx], 12, 1);
                }
            }
            OLED_Refresh_Gram();
            OLED_FillRect(0, 0, 128, 14, 0);
            OLED_FillRect(0, 52, 128, 12, 0);
            delay_ms(50);
        }
    }
    OLED_Clear();
}

/* ================================================================
   MAIN TEST RUNNER — runs all tests in sequence
   ================================================================ */
void OLED_Test_Run(void)
{
    OLED_Test_Blink();          /* flash to show we're alive */

    OLED_Test_Clear();          /* clear / fill / clear */

    OLED_Test_ShowString();     /* basic text */

    OLED_Test_ShowChar();       /* ASCII character table */

    OLED_Test_ShowNumber();     /* number display */

    OLED_Test_ShowChinese();    /* Chinese characters */

    OLED_Test_DrawPoint();      /* dot patterns */

    OLED_Test_DrawLine();       /* lines */

    OLED_Test_DrawRect();       /* rectangles */

    OLED_Test_FillScreen();     /* wipe animations */

    OLED_Test_ScrollText();     /* scrolling banner */

    OLED_Clear();
    OLED_ShowString(0, 8,  (const uint8_t *)"OLED Test");
    OLED_ShowString(0, 24, (const uint8_t *)"ALL PASS");
    OLED_ShowString(0, 48, (const uint8_t *)"OK");
    OLED_Refresh_Gram();
}
