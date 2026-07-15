#ifndef __MOTOR_TEST_H
#define __MOTOR_TEST_H

#include "../code/board.h"
#include "../code/motor.h"

/* 单动作测试 —— 每步都同步刷屏 */
void Motor_Test_Left_Forward(void);
void Motor_Test_Left_Backward(void);
void Motor_Test_Right_Forward(void);
void Motor_Test_Right_Backward(void);
void Motor_Test_Forward(void);
void Motor_Test_Backward(void);
void Motor_Test_TurnLeft(void);   /* 左轮反、右轮正 */
void Motor_Test_TurnRight(void);  /* 左轮正、右轮反 */
void Motor_Test_Stop(void);

/* Ramp */
void Motor_Test_Ramp_Left(void);
void Motor_Test_Ramp_Right(void);

/* 完整验证套件 */
void Motor_Test_Run(void);

/* 老的 A/B 识别序列 —— 保留备用 */
void Motor_Test_Identify(void);

#endif /* __MOTOR_TEST_H */
