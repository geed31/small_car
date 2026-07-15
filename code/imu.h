#ifndef _IMU_H_
#define _IMU_H_

#include "ti_msp_dl_config.h"
#include "board.h"

/* ================================================================
 * IMU (MPU6050) 语义化封装 — 互补滤波, 无 DMP
 * ----------------------------------------------------------------
 * 寄存器直接 I2C 读取 + 互补滤波. DMP 在 MSPM0G3507 上禁用了
 * (HardFault, 疑似 dmp_memory[] 固件数组过大).
 *
 * 单位:
 *   角度: 度 (deg)    roll [-180,180] / pitch [-90,90] / yaw 漂移
 *   角速度: LSB      ±2000 dps → dps = raw / 16.384f
 *   加速度: LSB      ±2G      → g   = raw / 16384.0f
 *   温度:  x10       25.3°C → 253 (避免浮点)
 * ================================================================ */

typedef struct {
    /* 姿态角 (deg), 由 DMP 融合得到 */
    float roll;
    float pitch;
    float yaw;

    /* 原始角速度 (LSB, ±2000 dps 量程) */
    short gx;
    short gy;
    short gz;

    /* 原始加速度 (LSB, ±2G 量程) */
    short ax;
    short ay;
    short az;
} IMU_Data_t;

/* --- 初始化 ---------------------------------------------------------
 * 完整初始化流程: MPU6050 寄存器配置 + DMP 固件加载 + 自检 + 使能.
 * 内部会阻塞若干秒 (self-test), OLED 需要提示 "IMU init..." 等待.
 * 返回 0 表示成功, 非 0 表示 who_am_i 校验失败 (会自动复位芯片重试).
 */
uint8_t IMU_Init(void);

/* --- 读取一次姿态 ---------------------------------------------------
 * 从 DMP FIFO 拉一个包, 更新 roll/pitch/yaw + 原始 gyro/accel.
 * FIFO 空时返回 0, 有新数据返回 1.  建议 5~10 ms 调一次.
 * data 可传 NULL, 只想让内部姿态更新时用.
 */
uint8_t IMU_Update(IMU_Data_t *data);

/* --- 单值读取 (基于最近一次 IMU_Update 的缓存) --------------------- */
float IMU_GetRoll(void);
float IMU_GetPitch(void);
float IMU_GetYaw(void);

/* --- 温度 (放大 10 倍的摄氏温度, e.g. 253 = 25.3°C) --------------- */
int   IMU_GetTempC10(void);

/* --- 清零 yaw: 把当前朝向当作 0°, 之后 IMU_GetYaw() 输出相对角度 ----- */
void IMU_ResetYaw(void);
/* --- 清零全部姿态: roll/pitch/yaw 全部重置为 0 --------------------- */
void IMU_ResetAll(void);
/* --- 探活: 返回 WHO_AM_I 是否 == 0x68 ------------------------------ */
uint8_t IMU_IsPresent(void);

#endif /* _IMU_H_ */
