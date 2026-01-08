#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f10x.h"

// 电机方向枚举
typedef enum {
    MOTOR_STOP = 0,    // 停止
    MOTOR_FORWARD,     // 正转
    MOTOR_BACKWARD,    // 反转
    MOTOR_BRAKE        // 制动
} Motor_Dir;

// 电机初始化
void Motor_Init(void);
void Motor_SetDirA(Motor_Dir dir);
void Motor_SetDirB(Motor_Dir dir);
void Motor_ControlA(Motor_Dir dir, uint16_t speed);
void Motor_ControlB(Motor_Dir dir, uint16_t speed);
// 直接输入PWM值控制电机（范围-7200~7200，正数正转，负数反转，0停止）
void motor(int Motor_1, int Motor_2);

#endif

