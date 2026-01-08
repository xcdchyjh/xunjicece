#ifndef PWM_H
#define PWM_H

#include "stm32f10x.h"

// 初始化PWM（TIM3，用于PWMA和PWMB）
void PWM_Init(void);

// 设置电机A的PWM占空比（0-7200对应0-100%）
void PWM_SetMotorA(uint16_t duty);

// 设置电机B的PWM占空比（0-7200对应0-100%）
void PWM_SetMotorB(uint16_t duty);

#endif

