#ifndef __LINE_H__
#define __LINE_H__

#include "stm32f10x.h"
#include "Encoder.h"

// 引用 main.c 中的全局计时变量
extern volatile uint32_t time;

// 传感器数量
#define ADC_N 8

// 基础PWM值(可动态调整)
extern int PWM_BASIC;

// PWM最大值
#define PWM_MAX 7200

// 转向PID参数
#define Kp 3.5f
#define Ki 0.0f
#define Kd 20.0f

// PID结构体
typedef struct {
    int now;   
    int last;  
    int sum;   
} pid;

extern pid left;
extern pid right;

// 速度环参数
extern float Velcity_Kp1;
extern float Velcity_Ki1;
extern float Velcity_Kd1;
extern float Velcity_Kp2;
extern float Velcity_Ki2;
extern float Velcity_Kd2;

// 函数声明
int Velocity_A(int target, int encoder);
int Velocity_B(int target, int encoder);
int whiteall(void);
void error_get(void);
void setspeed_pid(int direction);
void go_along_last(char RorL, int direction);

// === [新增] 跑图逻辑封装函数 ===
void Run_Square_Map(int target_loops); // 跑正方形 (数直角)
void Run_Normal_Map(int target_loops); // 跑普通赛道 (数起跑线)
void PID_Reset(void);// 用于清除PID历史和编码器记录

#endif
