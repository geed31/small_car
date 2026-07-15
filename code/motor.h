#ifndef _MOTOR_H
#define _MOTOR_H
#include "ti_msp_dl_config.h"
#include "board.h"

/* --- WHEELTEC 原始 API --- */
int Velocity_A(int TargetVelocity, int CurrentVelocity);
int Velocity_B(int TargetVelocity, int CurrentVelocity);
void Set_PWM(int pwmA,int pwmB);
int limit_PWM(int value,int low,int high);

/* --- 语义化封装 (映射经实测确认)
 *   A (AIN1=PA14 / AIN2=PA13 / PWM=PB2) —— 右轮
 *   B (BIN1=PA16 / BIN2=PA17 / PWM=PB3) —— 左轮
 * 对外统一约定: +PWM = 前进, -PWM = 后退 (方向已在实现里矫正)
 * 上层业务只需用 Motor_Set / Motor_SetLeft / Motor_SetRight 即可,
 * 不需要关心底层 A/B 或方向反转.
 */
void Motor_Set(int left_pwm, int right_pwm);
void Motor_SetLeft(int pwm);
void Motor_SetRight(int pwm);
void Motor_Stop(void);

#endif