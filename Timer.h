#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"
#include "Encoder.h"

// 声明全局时间变量，供其他文件使用
extern volatile uint32_t time;

void Timer_Init(void);

#endif

