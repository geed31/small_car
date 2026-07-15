/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 */

#include "include.h"
#include "test/imu_test.h"
#include "test/track_test.h"


int main(void)
{
	SYSCFG_DL_init();
	OLED_Init();
	Track_Test_Run();

	while (1) { delay_ms(200); }
}
