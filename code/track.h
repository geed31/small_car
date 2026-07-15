#ifndef _TRACK_H_
#define _TRACK_H_

#include "ti_msp_dl_config.h"
#include "board.h"

/* 8路循迹模块驱动
 * AD2/AD1/AD0 选通 CH1-CH8 (000=CH1, 111=CH8)
 * RECEIVE 读取当前选中通道的状态
 * 实测: 黑线=1, 白底/亮=0
 */

void    Track_Init(void);
void    Track_SelectChannel(uint8_t ch);
uint8_t Track_Read(uint8_t ch);
uint8_t Track_ReadAll(void);

#endif /* _TRACK_H_ */
