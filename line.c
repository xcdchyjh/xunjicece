#include "Motor.h"
#include "Encoder.h"
#include "sensor.h"
#include "Delay.h"
#include "stm32f10x.h"
#include "Timer.h"
#include "line.h"
#include "OLED.h"
#include "Motor.h"

// 速度输出范围(-7200~7200对应PWM值范围)
int Velocity_PWM1, Velocity_PWM2;

// 编码器数值
int encoder_A, encoder_B;

int Turn_Lock_State = 0;

// 速度环PID参数(电机A和B) - 
float Velcity_Kp1 = 0.0001f, Velcity_Ki1 = 0.0000001f, Velcity_Kd1 = 1.06f;
float Velcity_Kp2 = 0.0001f, Velcity_Ki2 = 0.0000001f, Velcity_Kd2 = 1.06f;

//float Velcity_Kp1 = 0.000122f, Velcity_Ki1 = 0, Velcity_Kd1 = 1.06f;
//float Velcity_Kp2 = 0.000122f, Velcity_Ki2 = 0, Velcity_Kd2 = 1.06f;

// 基础速度(PWM值)
int PWM_BASIC = 3500;

// 转向PID参数


// PID误差结构体实例
pid right = {0, 0, 0};
pid left = {0, 0, 0};

// 记录最后转向方向
char RorL = 'S';  // S=直行, L=左转, R=右转

int Vel_A_ControlVelocity = 0, Vel_A_Last_bias = 0;
int Vel_B_ControlVelocity = 0, Vel_B_Last_bias = 0;

void PID_Reset(void){
    // 1. 清除位置环PID历史
    left.now = 0; left.last = 0; left.sum = 0;
    right.now = 0; right.last = 0; right.sum = 0;
    
    // 2. 清除速度环PID历史
    Vel_A_ControlVelocity = 0; Vel_A_Last_bias = 0;
    Vel_B_ControlVelocity = 0; Vel_B_Last_bias = 0;
    
    // 3. 清除方向记忆
    RorL = 'S';
    
    // 4. 清除编码器读数 (读取一次即清除)
    Read_Encoder(4);
    Read_Encoder(2);
    
    // 5. 确保电机停止
    motor(0, 0);
    
    // 6. 稍微延时等待硬件稳定
    Delay_ms(200);
}

// 速度环PID控制(电机A)
int Velocity_A(int target, int encoder) {
    int Bias;
    Bias = target - encoder;
    Vel_A_ControlVelocity += Velcity_Kd1 * (Bias - Vel_A_Last_bias) + Velcity_Ki1 * Bias + Velcity_Kp1 * Bias;
    Vel_A_Last_bias = Bias;
    return Vel_A_ControlVelocity;
}

// 速度环PID控制(电机B)
int Velocity_B(int target, int encoder) {
    int Bias;
    Bias = target - encoder;
    Vel_B_ControlVelocity += Velcity_Kd2 * (Bias - Vel_B_Last_bias) + Velcity_Ki2 * Bias + Velcity_Kp2 * Bias;
    Vel_B_Last_bias = Bias;
    return Vel_B_ControlVelocity;
}

// 判断是否全为白色
int whiteall(void) {
    if (L3 + L2 + L1 + M0 + M1 + R1 + R2 + R3 == 0) return 1;
    else return 0;
}

// 获取循迹误差值
//void error_get(void) {
//    int error1 = 30, error2 = 150, error3 = 750;
//    if (L1 == 1) { left.now -= error1; right.now += error1; }
//    if (R1 == 1) { left.now += error1; right.now -= error1; }
//    if (L2 == 1) { left.now -= error2; right.now += error2; }
//    if (R2 == 1) { left.now += error2; right.now -= error2; }
//    if (L3 == 1) { left.now -= error3; right.now += error3; RorL = 'L'; }
//    if (R3 == 1) { left.now += error3; right.now -= error3; RorL = 'R'; }
//}

// [修改后] 获取循迹误差值 (带锐角弯互斥锁)
void error_get(void) {
    int error1 = 40, error2 = 150, error3 = 450;
    
    // 1. 解锁判断
    // 只有当中间传感器 (M0 或 M1) 重新检测到线，说明车身已回正，解除锁定
    if (M0 == 1 || M1 == 1) {
        Turn_Lock_State = 0;
    }

    // 2. 误差计算 (加入互斥逻辑)
    
    // --- 左侧传感器处理 ---
    // 只有在“非右转锁定”状态下，才读取左侧传感器
    if (Turn_Lock_State != 2) { 
        if (L1 == 1) {
            left.now -= error1;
            right.now += error1;
        }
        if (L2 == 1) {
            left.now -= error2;
            right.now += error2;
        }
        if (L3 == 1) {
            left.now -= error3;
            right.now += error3;
            RorL = 'L';         // 记录方向
            Turn_Lock_State = 1; // 【关键】触发左转锁定，接下来将忽略右侧信号
        }
    }

    // --- 右侧传感器处理 ---
    // 只有在“非左转锁定”状态下，才读取右侧传感器
    if (Turn_Lock_State != 1) {
        if (R1 == 1) {
            left.now += error1;
            right.now -= error1;
        }
        if (R2 == 1) {
            left.now += error2;
            right.now -= error2;
        }
        if (R3 == 1) {
            left.now += error3;
            right.now -= error3;
            RorL = 'R';         // 记录方向
            Turn_Lock_State = 2; // 【关键】触发右转锁定，接下来将忽略左侧信号
        }
    }
}

// 全白时沿最后方向继续行驶
void go_along_last(char RorL, int direction) {
    static int count = 0;
    int lastPWM1, lastPWM2;
    int hou = -3400, qian = 3800;
    
    if (count >= 1) {
        switch (RorL) {
            case 'R': lastPWM1 = hou; lastPWM2 = qian; break;
            case 'L': lastPWM1 = qian; lastPWM2 = hou; break;
            default: lastPWM1 = PWM_BASIC; lastPWM2 = PWM_BASIC; break;
        }
        while (whiteall()) { motor(lastPWM1, lastPWM2); }
    } else if (left.sum != 0) {
        switch (direction) {
            case 1: lastPWM1 = hou; lastPWM2 = qian; break;
            case 0: lastPWM1 = qian; lastPWM2 = hou; break;
            default: lastPWM1 = PWM_BASIC; lastPWM2 = PWM_BASIC; break;
        }
        while (whiteall()) { motor(lastPWM1, lastPWM2); }
        count = 10;
    }
}

// PID循迹主函数
void setspeed_pid(int direction) {
    int PWM1, PWM2;
    
    // 获取传感器误差
    error_get();
    
    // 检测全白(脱离赛道)
    if (whiteall()) {
        go_along_last(RorL, direction);
    }
    
    // 误差累加
    left.sum += left.now;
    right.sum += right.now;
    
    // 积分限幅,防止积分饱和
//    if (left.sum > 1000000) left.sum = 10000;
//    if (left.sum < -1000000) left.sum = -10000;
//    if (right.sum > 1000000) right.sum = 10000;
//    if (right.sum < -1000000) right.sum = -10000;
	
	int Integral_Limit = 2000; // 将限幅改小，防止积分饱和

	if (left.sum > Integral_Limit) left.sum = Integral_Limit;
	if (left.sum < -Integral_Limit) left.sum = -Integral_Limit;

	if (right.sum > Integral_Limit) right.sum = Integral_Limit;
	if (right.sum < -Integral_Limit) right.sum = -Integral_Limit;
    
    // 位置环PID计算目标速度
    Velocity_PWM1 = PWM_BASIC + Kp * right.now + Ki * right.sum + Kd * (right.now - right.last);
    Velocity_PWM2 = PWM_BASIC + Kp * left.now + Ki * left.sum + Kd * (left.now - left.last);
    
    // 读取编码器值
    encoder_A = Read_Encoder(4);  // TIM4对应电机A
    encoder_B = Read_Encoder(2);  // TIM2对应电机B
    
    // 速度环PID控制
    PWM1 = Velocity_A(Velocity_PWM1, encoder_A);
    PWM2 = Velocity_B(Velocity_PWM2, encoder_B);
    
    // 输出PWM控制电机
    motor(PWM1, PWM2);
    
    // 保存上次误差
    left.last = left.now;
    right.last = right.now;
    
    // 清零当前误差
    left.now = 0;
    right.now = 0;
}

//// =============================================
////  [优化] 正方形赛道 - 自动回起点 (无起跑线版)
//// =============================================

// 外部变量引用
//extern volatile uint32_t time; // 引用 main.c 定义的全局计时变量

//void Run_Square_Map(int target_loops) {
//    // 1. 初始化变量
//    int Total_Corners = target_loops * 4; // 目标总弯道数 (1圈4个弯)
//    int Corner_Count = 0;                 // 当前检测到的弯道数
//    
//    uint32_t T_Start_Run = 0;       // 起跑时刻
//    uint32_t T_First_Corner = 0;    // 第1个弯道时刻
//    uint32_t T_Compensation = 0;    // 需要补偿的时间(起点到第1个弯的时间)
//    uint32_t Last_Check_Time = 0;   // 防抖计时
//    
//    // 状态机标志: 0=首段路程, 1=中间循环, 2=末段补偿
//    int State = 0; 

//    // 2. 界面显示
//    OLED_Clear();
//    OLED_ShowString(1, 1, "Map: Square");
//    OLED_ShowString(2, 1, "Mode: AutoHome"); 
//    OLED_ShowString(3, 1, "Cnrs:");
//    
//    // 3. 记录起跑时刻
//    T_Start_Run = time;
//    Last_Check_Time = time;

//    while (1) {
//        // --- 循迹控制 ---
//        // 传入1表示允许在特殊情况(全白)下保持上一时刻状态
//        setspeed_pid(1); 
//        
//        // --- 弯道检测 ---
//        // 假设 L3 和 R3 是最外侧传感器，用于检测90度弯道
//        // 根据 sensor.c, 1代表检测到黑线(或白线，视传感器逻辑而定，通常灯亮为L3==1)
//        // 请根据实际情况调整判断条件，例如: (L3==1 || R3==1)
//        int is_corner = (L3 == 1 || R3 == 1); 

//        // 弯道防抖 (检测到弯道后，1.5秒内不再检测，防止重复计数)
//        if (is_corner && (time - Last_Check_Time > 150)) {
//            
//            // [状态 0]：如果是第1次遇到弯道，计算补偿时间
//            if (State == 0) {
//                T_First_Corner = time;
//                T_Compensation = T_First_Corner - T_Start_Run; // 计算出起点到第一个弯花了多久
//                State = 1; // 进入正常跑圈状态
//                
//                // 调试显示：显示补偿时间
//                OLED_ShowString(4, 1, "T_Comp:");
//                OLED_ShowNum(4, 8, T_Compensation, 3);
//            }
//            
//            // 计数增加
//            Corner_Count++;
//            Last_Check_Time = time; // 更新防抖时间
//            
//            // 更新屏幕
//            OLED_ShowNum(3, 6, Corner_Count, 2);
//            OLED_ShowString(3, 9, "/");
//            OLED_ShowNum(3, 10, Total_Corners, 2);
//        }

//        // --- 停止逻辑判断 ---
//        
//        // 当跑完所有弯道 (例如1圈4个弯)
//        if (Corner_Count >= Total_Corners) {
//            
//            // 进入 [状态 2]：末段补偿跑
//            // 从检测到最后一个弯道开始，再跑 T_Compensation 这么久
//            
//            uint32_t T_End_Phase_Start = time;
//            
//            // 循环执行补偿跑
//            while (time - T_End_Phase_Start < T_Compensation) {
//                setspeed_pid(1); // 继续循迹
//                Delay_us(100);
//            }
//            
//            // 时间到，停车
//            motor(0, 0); 
//            
//            // 显示完成
//            OLED_Clear();
//            OLED_ShowString(2, 2, "Finish!");
//            Delay_ms(2000); 
//            break; // 退出主循环
//        }
//        
//        Delay_us(100); // 循环延时，保护CPU
//    }
//}

// =============================================
//  [修改后] 跑正方形赛道 (通过数弯道计数)
//  适用场景：无起跑线，利用直角弯特征计数
// =============================================
void Run_Square_Map(int target_loops) {
    // 1. 重要：复位所有PID状态，防止上一轮的残留数据影响本轮
    PID_Reset();
    
    OLED_Clear();
    OLED_ShowString(1, 1, "Map: Square");
    OLED_ShowString(2, 1, "Wait Start...");
    Delay_ms(500); // 稍微停顿，让电压回升一点
    
    OLED_ShowString(2, 1, "Running...   ");
    OLED_ShowString(2, 12, "L:");
    OLED_ShowNum(2, 14, target_loops, 1);

    int Corner_Count = 0;
    int Total_Corners = target_loops * 4;
    
    uint32_t Last_Corner_Time = time; 

    while (1) {
        // --- 循迹 ---
        setspeed_pid(1); 

        // --- 弯道检测 (防抖1秒) ---
        if ((time - Last_Corner_Time > 100) && (L3 == 1 || R3 == 1)) {
            Corner_Count++;           
            Last_Corner_Time = time;  
            
            OLED_ShowString(3, 1, "Corners:");
            OLED_ShowNum(3, 10, Corner_Count, 2);
        }

        // --- 停止条件 ---
        if (Corner_Count >= Total_Corners) {
            // 延时冲过最后一个弯
            uint32_t stop_delay = time;
            while(time - stop_delay < 100) { // 约1000ms
                 setspeed_pid(1);
                 Delay_ms(5);
            }

            motor(0, 0); // 停车
            
            OLED_Clear();
            OLED_ShowString(2, 4, "Finished!");
            
            // 重要：跑完后再次复位，为下一次做准备
            Delay_ms(1000); 
            break; // 退出循环，返回菜单
        }
        
        // 降低循环频率，保证PID计算和按键响应正常
        Delay_ms(10); 
    }
}
// =============================================
//  [修改后] 跑正方形赛道 (改为时间控制: 1圈=8.9秒)
// =============================================
//void Run_Square_Map(int target_loops) {
//    // 1. 界面初始化
//    OLED_Clear();
//    OLED_ShowString(1, 1, "Map: Square"); // 显示当前是正方形
//    OLED_ShowString(2, 1, "Mode: Time");  // 提示是时间模式
//    
//    // 显示设定的目标圈数
//    OLED_ShowString(2, 12, "L:");
//    OLED_ShowNum(2, 14, target_loops, 1);

//    // 2. 计算总目标时间
//    // 8.9秒 = 890 * 10ms (因为定时器 time 变量每10ms加1)
//    // 如果觉得快了或慢了，微调这个 890 即可
//    uint32_t Time_Per_Loop = 800; 
//    uint32_t Total_Run_Time = target_loops * Time_Per_Loop;

//    // 3. 记录开始起跑的时刻
//    uint32_t Start_Run_Time = time;

//    while (1) {
//        // === 安全机制：按下 KEY3 (返回键) 强制停车退出 ===
////        if (KEY3 == 0) {
////            motor(0, 0);
////            break;
////        }

//        // 4. 计算已运行时间
//        uint32_t time_elapsed = time - Start_Run_Time;

//        // 5. 屏幕实时显示已跑时间 (格式: 12.3s)
//        OLED_ShowString(3, 1, "Time:");
//        OLED_ShowNum(3, 6, time_elapsed / 100, 2);       // 显示整数秒
//        OLED_ShowString(3, 8, ".");
//        OLED_ShowNum(3, 9, (time_elapsed % 100) / 10, 1); // 显示小数秒
//        OLED_ShowString(3, 11, "s");

//        // 6. 停止条件：时间达到目标
//        if (time_elapsed >= Total_Run_Time) {
//            motor(0, 0); // 停车
//            
//            OLED_Clear();
//            OLED_ShowString(2, 4, "Time Up!");    // 时间到
//            OLED_ShowString(3, 2, "Loops Done:"); // 完成圈数
//            OLED_ShowNum(3, 13, target_loops, 2);
//            
//            Delay_ms(3000); // 停3秒展示结果
//            break; // 退出函数，返回菜单
//        }

//        // 7. 正常循迹 (跑正方形也是用同样的PID循迹)
//        setspeed_pid(1);
//        Delay_us(100);
//    }
//}

// =============================================
//  [新增] 跑普通赛道逻辑 (数起跑线)
// =============================================
void Run_Normal_Map(int target_loops) {
	
	PID_Reset();
	
    // 界面初始化
    OLED_Clear();
    OLED_ShowString(1, 1, "Map: Normal");
    OLED_ShowString(2, 1, "Target Loops:");
    OLED_ShowNum(2, 14, target_loops, 2);

    int Line_Count = 0;
	int Corner_Count = 0;   // 弯道计数器
    uint32_t Last_Feature_Time = time;

    // 防止刚启动时车压在起跑线上导致误判
    // 先盲跑 0.5 秒冲出起跑线
    uint32_t start_run_time = time;
    while(time - start_run_time < 50) { // 500ms
        setspeed_pid(1);
        Delay_us(100);
    }

    while (1) {
        // 1. 循迹控制 (PID)
        setspeed_pid(1); 
		
        // 2. 特征识别 (路口 vs 弯道)
        // 防抖判定：距离上次特征识别必须超过一定时间 (如1500ms)
        if (time - Last_Feature_Time > 150) {
            
            // --- 情况A：识别路口 (L3 和 R3 同时黑) ---
            // 必须先判断路口，因为路口包含了L3和R3
            if (L3 == 1 && R3 == 1) {
                // 这里写路口要执行的代码
                OLED_ShowString(4, 1, "Type: Cross  "); 
                
                // 比如：路口不计入弯道数，或者单独计数
                // Cross_Count++; 
                
                // 更新防抖时间
                Last_Feature_Time = time; 
                
                // 蜂鸣器滴一声提示 (可选)
                // Beep_On(); Delay_ms(100); Beep_Off();
            }
            // --- 情况B：识别普通弯道 (只有一边黑) ---
            // 使用 else if，确保如果是路口就不再算作弯道
            else if (L3 == 1 || R3 == 1) {
                Corner_Count++;           
                Last_Feature_Time = time;  
                
                OLED_ShowString(4, 1, "Type: Corner ");
                OLED_ShowString(3, 1, "Count:");
                OLED_ShowNum(3, 8, Corner_Count, 2);
            }
        }

        // 3. 停止条件 (略...)
        // ...

        // 4. 循环延时
        Delay_ms(10); 
    }
}
