#ifndef __OLED_TEST_H
#define __OLED_TEST_H

#include "../code/board.h"
#include "../code/oled.h"

void OLED_Test_Clear(void);
void OLED_Test_ShowChar(void);
void OLED_Test_ShowNumber(void);
void OLED_Test_ShowString(void);
void OLED_Test_ShowChinese(void);
void OLED_Test_DrawPoint(void);
void OLED_Test_DrawLine(void);
void OLED_Test_DrawRect(void);
void OLED_Test_FillScreen(void);
void OLED_Test_Blink(void);
void OLED_Test_ScrollText(void);
void OLED_Test_Run(void);

#endif /* #ifndef __OLED_TEST_H */
