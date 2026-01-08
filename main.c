#include "stm32f10x.h"
#include "Motor.h"
#include "PWM.h"
#include "sensor.h"
#include "Encoder.h"
#include "Timer.h"
#include "line.h" // 包含了 Run_Square_Map 和 Run_Normal_Map
#include "Delay.h"
#include "sys.h"
#include "OLED.h"
#include "menu.h" 
#include "Key.h"

// 全局计时变量
volatile uint32_t time = 0;
uint32_t time_basic;

// 定时器中断
void TIM1_UP_IRQHandler(void) {
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET) {
        time++;  
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
    }
}

int main(void) {
    // 1. 硬件初始化
    Stm32_Clock_Init(9); 
    SystemInit();
    Delay_Init();         
    Motor_Init();         
    SENSOR_GPIO_Config(); 
    Encoder_Init_Tim2();  
    Encoder_Init_Tim4();  
    Timer_Init();         
    OLED_Init();
    key_init();
    
    OLED_Clear();
    Menu_Init(); 

    // 2. 主循环
    while (1) {
        // --- A. 显示菜单并等待选择 ---
        // 用户在菜单里选好 圈数(Loop_Target) 和 地图(Map_Selection)
        Menu_Run(); 
        
        // --- B. 根据选择执行不同的跑图逻辑 ---
        // Map_Selection 变量在 menu.c 定义，在 menu.h 声明 extern
        if (Map_Selection == 1) {
            // 地图2：正方形赛道 (数弯道)
            Run_Square_Map(Loop_Target);
        }
        else if (Map_Selection == 2) {
            // 地图1：普通赛道 (数起跑线)
            Run_Normal_Map(Loop_Target);
        }
        
        // 跑完后 break 出来，while(1) 会让程序再次进入 Menu_Run()，等待下一次开始
    }
}
