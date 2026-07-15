# 02 —— 电机驱动 A/B 映射 & 方向矫正

**日期**：2026-07-11
**关键词**：motor, Set_PWM, TB6612, 语义化 API, Motor_Stop, PWM compare

## 背景

WHEELTEC 电机驱动函数只有底层 `Set_PWM(pwmA, pwmB)`，A/B 到左/右轮的物理映射未知，正 PWM 是"前"还是"后"也未知，需要标定并封装成语义化 API。

## 硬件

| 电机 | 方向脚 | PWM 通道 |
|------|--------|----------|
| A | AIN1=PA14, AIN2=PA13 | PB2 (TIMG6.C0) |
| B | BIN1=PA16, BIN2=PA17 | PB3 (TIMG6.C1) |

## 排查 & 标定过程

写测试程序 `Motor_Test_Identify()`：依次单独驱动电机 A/B 的正反方向，OLED 同步显示当前动作，抬起小车让轮子悬空后观察。

**实测结果：**
- `Set_PWM(+, 0)` → **右轮**旋转，方向：车实际"后退方向"
- `Set_PWM(0, +)` → **左轮**旋转，方向：车实际"后退方向"

## 三个问题 & 修复

### 问题 1：A/B 到左/右映射未知

**修**：新增语义化 API（在 `code/motor.c/h`）

```c
void Motor_Set(int left_pwm, int right_pwm);  // 内部 Set_PWM(right,left)
void Motor_SetLeft(int pwm);
void Motor_SetRight(int pwm);
```

映射：**A = 右轮, B = 左轮**

### 问题 2：`Motor_Stop` / `Set_PWM(0,0)` 停不下来

**原因**：原 `Set_PWM` 里 `if(pwm>0) ... else ...` 两分支，`pwm==0` 时走 else 分支把 AIN1/BIN1 拉高、`Compare = ABS(0) = 0`。TIMG6 的比较模式下 `compare=0` 是否真"低"取决于 SysConfig 配置，某些配置下会输出满 duty，电机不停。

**修**：改成三分支，`pwm==0` 时**方向脚全清** + PWM=0：

```c
if(pwmA > 0) { /* 正转 */ }
else if(pwmA < 0) { /* 反转 */ }
else {
    DL_GPIO_clearPins(AIN_PORT, AIN_AIN1_PIN | AIN_AIN2_PIN);
    DL_Timer_setCaptureCompareValue(PWM_0_INST, 0, GPIO_PWM_0_C0_IDX);
}
```

新增 `Motor_Stop()` 显式刹车（无歧义）：CC 值清 0 + 两个方向脚 clear。

### 问题 3：`+PWM = 前进` 语义反了

实测正 PWM 车往"物理后退"方向跑，但业务代码想约定 `+PWM = 前进`。

**修**：在语义化封装层统一取反，底层 `Set_PWM` 语义不变：

```c
void Motor_Set(int left_pwm, int right_pwm)
{
    Set_PWM(-right_pwm, -left_pwm);   // 加负号，前后矫正
}
void Motor_SetLeft(int pwm)  { Set_PWM(0, -pwm); }
void Motor_SetRight(int pwm) { Set_PWM(-pwm, 0); }
```

好处：上层业务（PID、循迹、遥控）都用 `Motor_Set(+, +)` = 前进 直觉即可，不用记 A/B 和方向反转。

## 验证

`Motor_Test_Run()` 序列全部按预期运行：
- `Motor_Test_Forward()` → 车前进 ✓
- `Motor_Test_TurnLeft()` → 车头往左转 ✓
- 每步 `Motor_Stop()` → 真正停下 ✓

## 变更的文件

- `code/motor.c` —— `Set_PWM` 三分支修复 + `Motor_Set/SetLeft/SetRight/Stop` 实现
- `code/motor.h` —— 语义化 API 声明 + 映射注释
- `code/include.h` —— 加 `motor.h`
- `test/motor_test.c/h` —— 完整测试套件，用左右语义
- `small_car.c` —— main 调 `Motor_Test_Run()`

## 教训 —— 后续开发注意

1. **只用语义化 API**：业务代码只调 `Motor_Set / Motor_SetLeft / Motor_SetRight / Motor_Stop`，不要直接调 `Set_PWM(pwmA, pwmB)` — 后者是原厂 API，A/B 语义与左/右不一致，且没做方向矫正。
2. **停止一律用 `Motor_Stop()`**，不要传 0 给 `Motor_Set`（虽然现在也能停，但语义更清晰）。
3. **测试前抬起小车**，避免撞东西 / 跑掉。
4. 如果换电机接线，物理方向变化，**只需改 `Motor_Set/SetLeft/SetRight` 里的正负号**，上层完全不用改。
5. `Set_PWM(0, 0)` 现在也能真停下了，但依然建议叫 `Motor_Stop()` 表达意图。
