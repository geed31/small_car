# 开发日志索引

按时间倒序记录，最新的在最前。每条开发都独立成文件，方便定位。

## 索引

| 日期 | 文件 | 主题 |
|------|------|------|
| 2026-07-13 | [04-mpu6050-debug-to-working.md](04-mpu6050-debug-to-working.md) | MPU6050 调试全记录 —— I2C 死等→DMP HardFault→互补滤波落地 |
| 2026-07-13 | [03-mpu6050-imu-wrapper.md](03-mpu6050-imu-wrapper.md) | MPU6050/DMP 姿态封装 —— 语义化 IMU API + OLED 显示测试 |
| 2026-07-11 | [02-motor-driver-mapping.md](02-motor-driver-mapping.md) | 电机驱动 —— A/B 到左/右轮映射，方向矫正，Stop bug 修复 |
| 2026-07-11 | [01-oled-not-displaying.md](01-oled-not-displaying.md) | OLED 不显示排查 —— PLL 时钟源配错（HFCLK vs SYSOSC） |
| 2026-07-11 | [00-project-setup.md](00-project-setup.md) | 项目初始化、OLED 测试程序框架搭建 |

## 记录规范

每次完成一个可复现的调试成果就新增一份日志，命名 `NN-slug.md`，NN 递增两位数。日志包含：

1. **问题** —— 现象/触发条件
2. **排查过程** —— 试过什么、结论怎么得出的
3. **根因** —— 一句话
4. **修复** —— 修改的文件 + 关键代码/配置
5. **验证** —— 怎么确认修好了
6. **教训 / 后续注意点** —— 下次踩坑前 Claude/你自己怎么快速识别

不要在这里堆代码大段贴出，只贴关键片段 + 文件路径。
