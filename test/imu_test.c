/* ================================================================
 * imu_test.c - MPU6050 姿态角 OLED 显示 (互补滤波, 陀螺零偏校准)
 *
 * 启动时采样 500 次陀螺静止数据取零偏, 减掉后积分.
 * Yaw 漂移从 ~2°/s 降到 ~0.05°/s, 够用几分钟.
 * ================================================================ */

#include "imu_test.h"
#include "../Hardware/MPU6050.h"
#include "../Hardware/bsp_siic.h"
#include <math.h>


static void show_fixed(uint8_t x, uint8_t y, float val)
{
	uint8_t sg; long s, ip, fp;
	if (val < -999.0f) val = -999.0f;
	if (val >  999.0f) val =  999.0f;
	sg = (val < 0.0f) ? '-' : '+';
	if (val < 0.0f) val = -val;
	s  = (long)(val * 100.0f + 0.5f);
	ip = s / 100; fp = s % 100;
	OLED_ShowChar(x,      y, sg,                         16, 1);
	OLED_ShowChar(x + 8,  y, (uint8_t)('0'+(ip/100)%10), 16, 1);
	OLED_ShowChar(x + 16, y, (uint8_t)('0'+(ip/10)%10),  16, 1);
	OLED_ShowChar(x + 24, y, (uint8_t)('0'+(ip)%10),     16, 1);
	OLED_ShowChar(x + 32, y, '.',                         16, 1);
	OLED_ShowChar(x + 40, y, (uint8_t)('0'+(fp/10)%10),  16, 1);
	OLED_ShowChar(x + 48, y, (uint8_t)('0'+(fp)%10),     16, 1);
}

static void show_temp(uint8_t x, uint8_t y, float tc)
{
	long t10;
	if (tc < 0.0f) tc = 0.0f; if (tc > 99.9f) tc = 99.9f;
	t10 = (long)(tc * 10.0f + 0.5f);
	OLED_ShowChar(x,      y, (uint8_t)('0'+(t10/100)%10), 16, 1);
	OLED_ShowChar(x + 8,  y, (uint8_t)('0'+(t10/10)%10),  16, 1);
	OLED_ShowChar(x + 16, y, '.',                          16, 1);
	OLED_ShowChar(x + 24, y, (uint8_t)('0'+(t10)%10),     16, 1);
	OLED_ShowChar(x + 32, y, 'C',                          16, 1);
}


void IMU_Test_Run(void)
{
	uint8_t buf[14];
	int16_t ax, ay, az, gx, gy, gz;
	float   cf_roll, cf_pitch, cf_yaw;
	float   a_roll, a_pitch, temp_c;
	float   bias_gx = 0, bias_gy = 0, bias_gz = 0;
	int     frame  = 0;
	int     n;

	User_sIICDev.init();

	/* WHO_AM_I */
	OLED_Clear();
	OLED_ShowString(0, 0, (const uint8_t*)"who_am_i");
	OLED_Refresh_Gram();
	if (!MPU6050_testConnection()) {
		OLED_ShowString(0, 24, (const uint8_t*)"MPU6050 NG!");
		OLED_Refresh_Gram();
		while (1) { delay_ms(200); }
	}
	MPU6050_initialize();

	/* ================================================================
	 * 零偏校准: 静止 500 次采样, 取陀螺平均值
	 * OLED 显示进度条: "CAL: [====>    ]  NNN"
	 * ================================================================ */
	OLED_Clear();
	OLED_ShowString(0, 0, (const uint8_t*)"CAL: keep still");
	OLED_Refresh_Gram();

	{
		long sum_gx = 0, sum_gy = 0, sum_gz = 0;
		for (n = 0; n < 500; n++) {
			IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
			sum_gx += (int16_t)((buf[8]<<8)  | buf[9]);
			sum_gy += (int16_t)((buf[10]<<8) | buf[11]);
			sum_gz += (int16_t)((buf[12]<<8) | buf[13]);

			/* 每 50 次刷进度 */
			if ((n & 0x3F) == 0) {
				OLED_ShowString(0, 16, (const uint8_t*)"      ");
				OLED_ShowNumber(0, 16, n, 3, 16);
				OLED_ShowString(24, 16, (const uint8_t*)"/500");
				OLED_Refresh_Gram();
			}
			delay_ms(2);
		}
		bias_gx = (float)sum_gx / 500.0f;
		bias_gy = (float)sum_gy / 500.0f;
		bias_gz = (float)sum_gz / 500.0f;
	}

	/* 显示零偏值 */
	OLED_ShowString(0, 32, (const uint8_t*)"Bz:");
	OLED_ShowNumber(32, 32, (int32_t)bias_gz, 5, 12);
	OLED_ShowString(0, 48, (const uint8_t*)"       ");
	OLED_Refresh_Gram();
	delay_ms(800);

	/* 加速度计初始化 */
	IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
	ax = (int16_t)((buf[0]<<8) | buf[1]);
	ay = (int16_t)((buf[2]<<8) | buf[3]);
	az = (int16_t)((buf[4]<<8) | buf[5]);

	a_roll   = atan2f((float)ay, (float)az) * 57.29578f;
	a_pitch  = atan2f((float)-ax, sqrtf((float)((int32_t)ay*ay + (int32_t)az*az))) * 57.29578f;
	cf_roll  = a_roll;
	cf_pitch = a_pitch;
	cf_yaw   = 0.0f;

	/* 画标签 */
	OLED_Clear();
	OLED_ShowString(0,  0, (const uint8_t*)"R:");
	OLED_ShowString(0, 16, (const uint8_t*)"P:");
	OLED_ShowString(0, 32, (const uint8_t*)"Y:");
	OLED_ShowString(0, 48, (const uint8_t*)"T:");
	OLED_Refresh_Gram();

	/* ================================================================
	 * 主循环
	 * ================================================================ */
	{
		/* dt 覆盖完整迭代: delay_ms + OLED + I2C + math */
		uint32_t t_prev = Systick_getTick();

		while (1) {
			uint32_t t_now = Systick_getTick();
			uint32_t dt_ticks;
			if (t_prev >= t_now)
				dt_ticks = t_prev - t_now;
			else
				dt_ticks = t_prev + (SysTickMAX_COUNT - t_now);
			float dt_real = (float)dt_ticks / 80000000.0f;
			t_prev = t_now;

			IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
			ax = (int16_t)((buf[0]<<8)  | buf[1]);
			ay = (int16_t)((buf[2]<<8)  | buf[3]);
			az = (int16_t)((buf[4]<<8)  | buf[5]);
			gx = (int16_t)((buf[8]<<8)  | buf[9]);
			gy = (int16_t)((buf[10]<<8) | buf[11]);
			gz = (int16_t)((buf[12]<<8) | buf[13]);

			a_roll  = atan2f((float)ay, (float)az) * 57.29578f;
			a_pitch = atan2f((float)-ax, sqrtf((float)((int32_t)ay*ay + (int32_t)az*az))) * 57.29578f;

			cf_roll  += ((float)gx - bias_gx) * dt_real / 16.384f;
			cf_roll   = cf_roll  * 0.98f + a_roll  * 0.02f;

			cf_pitch += ((float)gy - bias_gy) * dt_real / 16.384f;
			cf_pitch  = cf_pitch * 0.98f + a_pitch * 0.02f;

			cf_yaw  += ((float)gz - bias_gz) * dt_real / 16.384f;
			if (cf_yaw >  180.0f) cf_yaw -= 360.0f;
			if (cf_yaw < -180.0f) cf_yaw += 360.0f;

			{
				int16_t rt = (int16_t)((buf[6]<<8) | buf[7]);
				temp_c = (float)rt / 340.0f + 36.53f;
			}

			if ((++frame & 0x0F) == 0) {
				show_fixed(24,  0, cf_roll);
				show_fixed(24, 16, cf_pitch);
				show_fixed(24, 32, cf_yaw);
				show_temp (24, 48, temp_c);
				OLED_Refresh_Gram();
			}

			delay_ms(5);
		}
	}
}
