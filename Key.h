#ifndef __KEY_H
#define	__KEY_H

#include "stm32f10x.h"
#include <string.h>
#include "OLED.h"
#include "delay.h"

#define KEY0 GPIO_ReadInputDataBit(GPIOD,GPIO_Pin_10)
#define KEY1 GPIO_ReadInputDataBit(GPIOD,GPIO_Pin_11)
#define KEY2 GPIO_ReadInputDataBit(GPIOD,GPIO_Pin_12)
#define KEY3 GPIO_ReadInputDataBit(GPIOD,GPIO_Pin_13)

void key_init(void);
void oledshow_key(int line);

char ScanKey(void);

#endif

