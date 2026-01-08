#include "sensor.h"
#include "stm32f10x.h"

// 传感器GPIO初始化
void SENSOR_GPIO_Config(void) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 |
                                 GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
}

// 读取指定通道的传感器值(0=黑,1=白)
unsigned char digtal(unsigned char channel) {
    switch(channel) {
        case 1: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_7) ? 1 : 0;
        case 2: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_8) ? 1 : 0;
        case 3: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_9) ? 1 : 0;
        case 4: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_10) ? 1 : 0;
        case 5: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_11) ? 1 : 0;
        case 6: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_12) ? 1 : 0;
        case 7: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_14) ? 1 : 0;
        case 8: return GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_15) ? 1 : 0;
        default: return 0;
    }
}

