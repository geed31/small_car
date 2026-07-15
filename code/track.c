#include "track.h"

/* AD0/AD1/AD2 三根地址线都在 PORTA, 用掩码批量操作 */
#define TRACK_AD_MASK  (Track_AD0_PIN | Track_AD1_PIN | Track_AD2_PIN)

/* 初始化: 地址线输出, 初始全低 (选中 CH1) */
void Track_Init(void)
{
    /* SysConfig 已配好方向, 这里确保输出使能并清零 */
    DL_GPIO_enableOutput(Track_PORT, TRACK_AD_MASK);
    DL_GPIO_clearPins(Track_PORT, TRACK_AD_MASK);
}

/* 选通 CH1-CH8
 * ch 范围 1-8, 超出不做任何操作
 * AD0=bit0, AD1=bit1, AD2=bit2
 */
void Track_SelectChannel(uint8_t ch)
{
    uint8_t idx;

    if (ch < 1 || ch > 8) return;

    idx = ch - 1;  /* 0-7 */

    /* 先清空所有地址线 */
    DL_GPIO_clearPins(Track_PORT, TRACK_AD_MASK);

    /* 按位设置 */
    if (idx & 0x01) DL_GPIO_setPins(Track_PORT, Track_AD0_PIN);
    if (idx & 0x02) DL_GPIO_setPins(Track_PORT, Track_AD1_PIN);
    if (idx & 0x04) DL_GPIO_setPins(Track_PORT, Track_AD2_PIN);
}

/* 读指定通道: 选通 → 延时稳定 → 读 RECEIVE → 返回 0/1 */
uint8_t Track_Read(uint8_t ch)
{
    Track_SelectChannel(ch);
    delay_us(10);  /* 多路选择器切换稳定 */

    if (DL_GPIO_readPins(Track_PORT, Track_RECEIVE_PIN))
        return 1;
    else
        return 0;
}

/* 读全部 8 路, bit[0]=CH1 .. bit[7]=CH8 */
uint8_t Track_ReadAll(void)
{
    uint8_t i, result = 0;

    for (i = 0; i < 8; i++) {
        if (Track_Read(i + 1))
            result |= (1 << i);
    }

    return result;
}
