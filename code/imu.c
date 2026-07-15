/* ================================================================
 * imu.c - MPU6050 姿态传感器语义化封装 (互补滤波 + 零偏校准)
 *
 * I2C 寄存器直达, 不依赖 inv_mpu/DMP.
 * IMU_Init 里做 500 次陀螺零偏采样, 减偏置后积分.
 * Yaw 漂移 ~0.05°/s, 够用几分钟.
 * ================================================================ */

#include "imu.h"
#include "MPU6050.h"
#include "bsp_siic.h"
#include <math.h>


static IMU_Data_t  s_last;
static uint8_t     s_init_ok = 0;
static float       bias_gx, bias_gy, bias_gz;


/* ---- IMU_IsPresent ---- */
uint8_t IMU_IsPresent(void)
{
	uint8_t id;
	IICreadBytes(devAddr, MPU6050_RA_WHO_AM_I, 1, &id);
	return (id == 0x68);
}


/* ---- IMU_Init: siic + 寄存器 + 零偏校准 ---- */
uint8_t IMU_Init(void)
{
	uint8_t buf[14];
	long    sum_gx, sum_gy, sum_gz;
	int     n;

	User_sIICDev.init();

	if (!IMU_IsPresent())
		return 1;

	MPU6050_initialize();

	/* 零偏校准: 500 次采样 (~1s) */
	sum_gx = sum_gy = sum_gz = 0;
	for (n = 0; n < 500; n++) {
		IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
		sum_gx += (int16_t)((buf[8]<<8)  | buf[9]);
		sum_gy += (int16_t)((buf[10]<<8) | buf[11]);
		sum_gz += (int16_t)((buf[12]<<8) | buf[13]);
		delay_ms(2);
	}
	bias_gx = (float)sum_gx / 500.0f;
	bias_gy = (float)sum_gy / 500.0f;
	bias_gz = (float)sum_gz / 500.0f;

	/* 首帧加速度角初始化互补滤波状态 */
	IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
	{
		int16_t ay = (int16_t)((buf[2]<<8) | buf[3]);
		int16_t az = (int16_t)((buf[4]<<8) | buf[5]);
		int16_t ax = (int16_t)((buf[0]<<8) | buf[1]);
		s_last.roll  = atan2f((float)ay, (float)az) * 57.29578f;
		s_last.pitch = atan2f((float)-ax,
		                       sqrtf((float)((int32_t)ay*ay+(int32_t)az*az)))
		               * 57.29578f;
		s_last.yaw   = 0.0f;
	}

	s_init_ok = 1;
	return 0;
}


/* ---- IMU_Update: 读 14 字节, 互补滤波 ---- */
uint8_t IMU_Update(IMU_Data_t *data)
{
	uint8_t buf[14];
	int16_t ax, ay, az, gx, gy, gz;
	float   a_roll, a_pitch;

	if (!s_init_ok) return 0;

	{
		uint32_t t0 = Systick_getTick();

		IICreadBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buf);
		ax = (int16_t)((buf[0]<<8)  | buf[1]);
		ay = (int16_t)((buf[2]<<8)  | buf[3]);
		az = (int16_t)((buf[4]<<8)  | buf[5]);
		gx = (int16_t)((buf[8]<<8)  | buf[9]);
		gy = (int16_t)((buf[10]<<8) | buf[11]);
		gz = (int16_t)((buf[12]<<8) | buf[13]);

		a_roll  = atan2f((float)ay, (float)az) * 57.29578f;
		a_pitch = atan2f((float)-ax,
		                 sqrtf((float)((int32_t)ay*ay + (int32_t)az*az)))
		          * 57.29578f;

		uint32_t t1     = Systick_getTick();
		uint32_t elapsed = (t0 >= t1) ? (t0 - t1)
		                              : (t0 + SysTickMAX_COUNT - t1);
		float dt_real = (float)elapsed / 80000000.0f;

		s_last.roll  += ((float)gx - bias_gx) * dt_real / 16.384f;
		s_last.roll   = s_last.roll  * 0.98f + a_roll  * 0.02f;

		s_last.pitch += ((float)gy - bias_gy) * dt_real / 16.384f;
		s_last.pitch  = s_last.pitch * 0.98f + a_pitch * 0.02f;

		s_last.yaw  += ((float)gz - bias_gz) * dt_real / 16.384f;
		if (s_last.yaw >  180.0f) s_last.yaw -= 360.0f;
		if (s_last.yaw < -180.0f) s_last.yaw += 360.0f;
	}

	s_last.gx = gx; s_last.gy = gy; s_last.gz = gz;
	s_last.ax = ax; s_last.ay = ay; s_last.az = az;

	if (data) *data = s_last;
	return 1;
}


float IMU_GetRoll(void)  { return s_last.roll;  }
float IMU_GetPitch(void) { return s_last.pitch; }
float IMU_GetYaw(void)   { return s_last.yaw;   }

void IMU_ResetYaw(void)  { s_last.yaw = 0.0f; }
void IMU_ResetAll(void)  { s_last.roll = 0.0f; s_last.pitch = 0.0f; s_last.yaw = 0.0f; }


int IMU_GetTempC10(void)
{
	uint8_t buf[2];
	int16_t rt;
	IICreadBytes(devAddr, MPU6050_RA_TEMP_OUT_H, 2, buf);
	rt = (int16_t)((buf[0]<<8) | buf[1]);
	return (int)((float)rt / 340.0f * 10.0f + 365.3f + 0.5f);
}
