#include "motor_test.h"
#include "../code/oled.h"

/*
 * 电机测试
 *
 * 硬件映射 (实测):
 *   PWM A  (AIN=PA14/PA13, PB2)  ->  右轮
 *   PWM B  (BIN=PA16/PA17, PB3)  ->  左轮
 *
 * 通过 Motor_Set(left,right) / Motor_SetLeft / Motor_SetRight 使用左右语义,
 * 避免记 A/B.
 *
 * Stop 通过 Motor_Stop() —— 方向脚全清 + PWM 占空=0, 保证真停下.
 */

#define MTEST_PWM       3000
#define MTEST_MAX_PWM   6000
#define MTEST_HOLD_MS   2000
#define MTEST_GAP_MS    1500

static void mtest_show(const char *l1, const char *l2, const char *l3)
{
    memset(OLED_GRAM, 0, 128 * 8 * sizeof(u8));
    OLED_ShowString(0, 0,  (uint8_t *)"MOTOR TEST");
    if (l1) OLED_ShowString(0, 16, (uint8_t *)l1);
    if (l2) OLED_ShowString(0, 32, (uint8_t *)l2);
    if (l3) OLED_ShowString(0, 48, (uint8_t *)l3);
    OLED_Refresh_Gram();
}

static void mtest_hold_stop(uint32_t action_ms, uint32_t gap_ms)
{
    while (action_ms > 200) { delay_ms(200); action_ms -= 200; }
    if (action_ms) delay_ms(action_ms);
    Motor_Stop();
    while (gap_ms > 200) { delay_ms(200); gap_ms -= 200; }
    if (gap_ms) delay_ms(gap_ms);
}

/* ============================================================
   单轮动作
   ============================================================ */

void Motor_Test_Left_Forward(void)
{
    mtest_show("LEFT wheel", "FORWARD", "");
    Motor_SetLeft(MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_Left_Backward(void)
{
    mtest_show("LEFT wheel", "BACKWARD", "");
    Motor_SetLeft(-MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_Right_Forward(void)
{
    mtest_show("RIGHT wheel", "FORWARD", "");
    Motor_SetRight(MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_Right_Backward(void)
{
    mtest_show("RIGHT wheel", "BACKWARD", "");
    Motor_SetRight(-MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

/* ============================================================
   双轮动作
   ============================================================ */

void Motor_Test_Forward(void)
{
    mtest_show("BOTH wheels", "FORWARD", "should go +");
    Motor_Set(MTEST_PWM, MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_Backward(void)
{
    mtest_show("BOTH wheels", "BACKWARD", "should go -");
    Motor_Set(-MTEST_PWM, -MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_TurnLeft(void)
{
    mtest_show("TURN LEFT", "L: back", "R: fwd");
    Motor_Set(-MTEST_PWM, MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_TurnRight(void)
{
    mtest_show("TURN RIGHT", "L: fwd", "R: back");
    Motor_Set(MTEST_PWM, -MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);
}

void Motor_Test_Stop(void)
{
    mtest_show("STOP", "", "");
    Motor_Stop();
    delay_ms(MTEST_GAP_MS);
}

/* ============================================================
   Ramp
   ============================================================ */

void Motor_Test_Ramp_Left(void)
{
    int pwm;
    mtest_show("LEFT: RAMP UP", "0 -> MAX", "");
    for (pwm = 0; pwm <= MTEST_MAX_PWM; pwm += 200) {
        Motor_SetLeft(pwm);
        delay_ms(80);
    }
    mtest_show("LEFT: RAMP DN", "MAX -> 0", "");
    for (pwm = MTEST_MAX_PWM; pwm >= 0; pwm -= 200) {
        Motor_SetLeft(pwm);
        delay_ms(80);
    }
    Motor_Stop();
    delay_ms(MTEST_GAP_MS);
}

void Motor_Test_Ramp_Right(void)
{
    int pwm;
    mtest_show("RIGHT: RAMP UP", "0 -> MAX", "");
    for (pwm = 0; pwm <= MTEST_MAX_PWM; pwm += 200) {
        Motor_SetRight(pwm);
        delay_ms(80);
    }
    mtest_show("RIGHT: RAMP DN", "MAX -> 0", "");
    for (pwm = MTEST_MAX_PWM; pwm >= 0; pwm -= 200) {
        Motor_SetRight(pwm);
        delay_ms(80);
    }
    Motor_Stop();
    delay_ms(MTEST_GAP_MS);
}

/* ============================================================
   验证套件 —— 用左右语义
   ============================================================ */
void Motor_Test_Run(void)
{
    mtest_show("LIFT CAR UP!", "wheels off gnd", "start in 3s");
    delay_ms(3000);

    Motor_Test_Left_Forward();
    Motor_Test_Left_Backward();
    Motor_Test_Right_Forward();
    Motor_Test_Right_Backward();
    Motor_Test_Forward();
    Motor_Test_Backward();
    Motor_Test_TurnLeft();
    Motor_Test_TurnRight();
    Motor_Test_Ramp_Left();
    Motor_Test_Ramp_Right();
    Motor_Test_Stop();

    mtest_show("ALL DONE", "motor OK", "");
}

/* ============================================================
   老的 A/B 识别序列 (跑一次就好, 已经知道映射了留着备用)
   ============================================================ */
void Motor_Test_Identify(void)
{
    mtest_show("LIFT CAR UP!", "wheels off gnd", "start in 3s");
    delay_ms(3000);

    mtest_show("A: +PWM", "B: STOP", "watch");
    Set_PWM(MTEST_PWM, 0);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);

    mtest_show("A: -PWM", "B: STOP", "watch");
    Set_PWM(-MTEST_PWM, 0);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);

    mtest_show("A: STOP", "B: +PWM", "watch");
    Set_PWM(0, MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);

    mtest_show("A: STOP", "B: -PWM", "watch");
    Set_PWM(0, -MTEST_PWM);
    mtest_hold_stop(MTEST_HOLD_MS, MTEST_GAP_MS);

    mtest_show("IDENTIFY DONE", "A=right", "B=left");
}
