#ifndef __SYS_H
#define __SYS_H

#include "stm32f10x.h"

// º¯ÊýÉùÃ÷
void MY_NVIC_SetVectorTable(u32 NVIC_VectTab, u32 Offset);
void MY_NVIC_PriorityGroupConfig(u8 NVIC_Group);
void MY_NVIC_Init(u8 NVIC_PreemptionPriority, u8 NVIC_SubPriority, u8 NVIC_Channel, u8 NVIC_Group);
void Ex_NVIC_Config(u8 GPIOx, u8 BITx, u8 TRIM);
void MYRCC_DeInit(void);
void Sys_Soft_Reset(void);
void JTAG_Set(u8 mode);
void Stm32_Clock_Init(u8 PLL);

#endif

