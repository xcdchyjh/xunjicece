#include "encoder.h"
#include "stm32f10x_gpio.h"

/**
  * @brief  初始化TIM2为编码器接口模式(电机B，PA0/PA1)
  * @param  无
  * @retval 无
  */
void Encoder_Init_Tim2(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    // 配置PA0/PA1为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 定时器配置
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.TIM_Prescaler = 0; // 不分频
    TIM_TimeBaseStructure.TIM_Period = 65535; // 计数范围
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    // 编码器模式配置
    TIM_EncoderInterfaceConfig(TIM2, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    
    // 滤波配置
    TIM_ICStructInit(&TIM_ICInitStructure);
    TIM_ICInitStructure.TIM_ICFilter = 10;
    TIM_ICInit(TIM2, &TIM_ICInitStructure);

    // 清除标志位
    TIM_ClearFlag(TIM2, TIM_FLAG_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    
    // 重置计数器
    TIM_SetCounter(TIM2, 0);
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  初始化TIM4为编码器接口模式(电机A，PB6/PB7)
  * @param  无
  * @retval 无
  */
void Encoder_Init_Tim4(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    // 配置PB6/PB7为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 定时器配置
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_Period = 65535;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);

    // 编码器模式配置
    TIM_EncoderInterfaceConfig(TIM4, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    
    // 滤波配置
    TIM_ICStructInit(&TIM_ICInitStructure);
    TIM_ICInitStructure.TIM_ICFilter = 10;
    TIM_ICInit(TIM4, &TIM_ICInitStructure);

    // 清除标志位
    TIM_ClearFlag(TIM4, TIM_FLAG_Update);
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);
    
    // 重置计数器
    TIM_SetCounter(TIM4, 0);
    TIM_Cmd(TIM4, ENABLE);
}

/**
  * @brief  读取指定定时器的编码器计数值(单位时间内) - 简化版，参考学长版
  * @param  TIMX:定时器编号(2=TIM2,4=TIM4)
  * @retval 编码器计数值(带方向)
  */
int16_t Read_Encoder(u8 TIMX)
{
    int16_t Encoder_TIM;
    switch(TIMX)
    {
        case 2:
            Encoder_TIM = (short)TIM2->CNT;
            TIM2->CNT = 0;
            break;
        case 4:
            Encoder_TIM = (short)TIM4->CNT;
            TIM4->CNT = 0;
            break;
        default:
            Encoder_TIM = 0;
            break;
    }
    return Encoder_TIM;
}

/**
  * @brief  TIM2中断处理函数 - 简化版
  * @param  无
  * @retval 无
  */
void TIM2_IRQHandler(void)
{
    if(TIM2->SR & 0x0001) // 溢出中断标志
    {
    
    }
    TIM2->SR &= ~(1 << 0); // 清除中断标志
}

/**
  * @brief  TIM4中断处理函数 - 简化版
  * @param  无
  * @retval 无
  */
void TIM4_IRQHandler(void)
{
    if(TIM4->SR & 0x0001) // 溢出中断标志
    {
        
    }
    TIM4->SR &= ~(1 << 0); // 清除中断标志
}


