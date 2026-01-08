#ifndef _ENCODER_H
#define _ENCODER_H

#include "stm32f10x.h"

// 分别初始化TIM2和TIM4为编码器模式
void Encoder_Init_Tim2(void);
void Encoder_Init_Tim4(void);
// 读取指定定时器的编码器值（2=TIM2，4=TIM4）
int16_t Read_Encoder(u8 TIMX);

#endif

