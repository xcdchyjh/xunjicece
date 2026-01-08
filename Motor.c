#include "Motor.h"
#include "PWM.h"
#include "delay.h"
#include <math.h>

// 电机初始化(控制引脚+PWM)
void Motor_Init(void) {
    // 使能GPIOB时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // 配置控制引脚(AIN1=PB14, AIN2=PB15, BIN1=PB13, BIN2=PB12)
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 初始化时停止电机
    Motor_SetDirA(MOTOR_STOP);
    Motor_SetDirB(MOTOR_STOP);
    
    // 初始化PWM
    PWM_Init();
}

// 设置电机A方向
void Motor_SetDirA(Motor_Dir dir) {
    switch (dir) {
        case MOTOR_STOP:      // 停止：AIN1=0, AIN2=0
            GPIO_ResetBits(GPIOB, GPIO_Pin_14 | GPIO_Pin_15);
            break;
        case MOTOR_FORWARD:   // 正转：AIN1=1, AIN2=0
            GPIO_SetBits(GPIOB, GPIO_Pin_14);
            GPIO_ResetBits(GPIOB, GPIO_Pin_15);
            break;
        case MOTOR_BACKWARD:  // 反转：AIN1=0, AIN2=1
            GPIO_ResetBits(GPIOB, GPIO_Pin_14);
            GPIO_SetBits(GPIOB, GPIO_Pin_15);
            break;
        case MOTOR_BRAKE:     // 制动：AIN1=1, AIN2=1
            GPIO_SetBits(GPIOB, GPIO_Pin_14 | GPIO_Pin_15);
            break;
    }
}

// 设置电机B方向
void Motor_SetDirB(Motor_Dir dir) {
    switch (dir) {
        case MOTOR_STOP:      // 停止：BIN1=0, BIN2=0
            GPIO_ResetBits(GPIOB, GPIO_Pin_13 | GPIO_Pin_12);
            break;
        case MOTOR_FORWARD:   // 正转：BIN1=1, BIN2=0
            GPIO_SetBits(GPIOB, GPIO_Pin_13);
            GPIO_ResetBits(GPIOB, GPIO_Pin_12);
            break;
        case MOTOR_BACKWARD:  // 反转：BIN1=0, BIN2=1
            GPIO_ResetBits(GPIOB, GPIO_Pin_13);
            GPIO_SetBits(GPIOB, GPIO_Pin_12);
            break;
        case MOTOR_BRAKE:     // 制动：BIN1=1, BIN2=1
            GPIO_SetBits(GPIOB, GPIO_Pin_13 | GPIO_Pin_12);
            break;
    }
}

// 控制电机A(方向+速度)
void Motor_ControlA(Motor_Dir dir, uint16_t speed) {
    Motor_SetDirA(dir);
    PWM_SetMotorA(speed);
}

// 控制电机B(方向+速度)
void Motor_ControlB(Motor_Dir dir, uint16_t speed) {
    Motor_SetDirB(dir);
    PWM_SetMotorB(speed);
}

// 简化电机控制(左右电机PWM值，支持正负方向)
void motor(int Motor_1, int Motor_2) {
    // 当PWM为0时显式设置为停止状态
    if (Motor_1 == 0) {
        Motor_SetDirA(MOTOR_STOP);
        PWM_SetMotorA(0);
    } else {
        uint16_t pwmA = (uint16_t)fabs(Motor_1);
        // 限制最大PWM值为7200
        if (pwmA > 7200) pwmA = 7200;
        if (Motor_1 > 0) Motor_ControlA(MOTOR_FORWARD, pwmA);
        else Motor_ControlA(MOTOR_BACKWARD, pwmA);
    }

    if (Motor_2 == 0) {
        Motor_SetDirB(MOTOR_STOP);
        PWM_SetMotorB(0);
    } else {
        uint16_t pwmB = (uint16_t)fabs(Motor_2);
        if (pwmB > 7200) pwmB = 7200;
        if (Motor_2 > 0) Motor_ControlB(MOTOR_FORWARD, pwmB);
        else Motor_ControlB(MOTOR_BACKWARD, pwmB);
    }
}

