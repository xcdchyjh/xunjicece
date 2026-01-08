#include "menu.h"
#include "stm32f10x.h"
#include "Key.h"
#include "OLED.h"
#include "Delay.h"
#include "line.h" 

// ==========================================
// 全局变量定义
// ==========================================
int Loop_Target = 1;    // 默认跑 1 圈
int Map_Selection = 1;  // 默认地图 1

// ==========================================
// 菜单配置
// ==========================================
#define SETTING_ITEMS_NUM  5  // 菜单项总数 (速度, 圈数, 地图, Kp, Kd)
#define VISIBLE_LINES      3  // 屏幕能显示的行数 (第2,3,4行)

// 菜单项索引枚举
enum {
    ITEM_SPEED = 0,
    ITEM_LOOPS,
    ITEM_MAP,
    ITEM_KP,
    ITEM_KD
};

// 菜单状态枚举
typedef enum {
    MENU_MAIN = 0,
    MENU_SETTINGS,
    MENU_EDIT_INT,     // 正在编辑整数
    MENU_EDIT_FLOAT    // 正在编辑浮点数
} MenuState_t;

// 内部变量
static uint8_t cursor_main = 0;      
static uint8_t cursor_settings = 0;  // 设置菜单的光标 (0 ~ SETTING_ITEMS_NUM-1)
static uint8_t scroll_offset = 0;    // 滚动偏移量 (0 ~ SETTING_ITEMS_NUM-VISIBLE_LINES)
static MenuState_t current_state = MENU_MAIN;

// 编辑指针
static int* pIntVal = 0;
static float* pFloatVal = 0;

// 按键读取 (保持防抖)
// 修改 menu.c 中的这个函数
uint8_t Menu_GetKey(void) {
    uint8_t key_val = 0;
    
    // 使用静态变量记录按键状态 (0=松开, 1=按下)
    // static 变量的值在函数调用结束后会保留
    static uint8_t key_state = 0; 

    // 检测是否有任意键按下 (低电平有效)
    if (KEY0 == 0 || KEY1 == 0 || KEY2 == 0 || KEY3 == 0) {
        
        // 只有之前是"松开"状态，现在检测到按下，才算是有效触发
        if (key_state == 0) {
            Delay_ms(20); // 物理消抖
            
            // 再次确认是哪个键
            if      (KEY0 == 0) key_val = 2;
            else if (KEY1 == 0) key_val = 1;
            else if (KEY2 == 0) key_val = 3;
            else if (KEY3 == 0) key_val = 4;
            
            if (key_val != 0) {
                key_state = 1; // 【关键】上锁！标记为"已按下"
                return key_val; // 返回键值
            }
        }
        // 如果 key_state 已经是 1 了 (说明你还按着没松手)，
        // 这里什么都不做，直接返回 0，忽略所有信号
    } 
    else {
        // 所有按键都变回高电平了 (说明手松开了)
        key_state = 0; // 【关键】解锁！准备接收下一次按键
    }
    
    return 0;
}

// 显示主菜单
void Show_Main_Menu(void) {
    OLED_ShowString(1, 1, "== Main Menu ==");
    OLED_ShowString(2, 2, "Run Mode");
    OLED_ShowString(3, 2, "Settings");
    
    // 清除多余行 (防止从设置菜单退回来有残留)
    OLED_ShowString(4, 1, "                ");
    
    OLED_ShowString(2, 1, " ");
    OLED_ShowString(3, 1, " ");
    OLED_ShowString(2 + cursor_main, 1, ">");
}

// === 核心：滚动显示设置菜单 ===
void Show_Settings_Menu(void) {
    OLED_ShowString(1, 1, "== Settings ==");
    
    // 动态计算: 确保光标始终在可视窗口内
    // 如果光标跑到了窗口上面 -> 窗口上移
    if (cursor_settings < scroll_offset) {
        scroll_offset = cursor_settings;
    }
    // 如果光标跑到了窗口下面 -> 窗口下移
    if (cursor_settings >= scroll_offset + VISIBLE_LINES) {
        scroll_offset = cursor_settings - VISIBLE_LINES + 1;
    }

    // 循环绘制 3 行内容
    for (int i = 0; i < VISIBLE_LINES; i++) {
        int item_index = scroll_offset + i; // 当前行对应的菜单项索引
        int line_y = 2 + i;                 // OLED 屏幕行号 (2,3,4)
        
        // 先清除该行
        OLED_ShowString(line_y, 1, "                ");
        
        // 如果索引越界，跳过
        if (item_index >= SETTING_ITEMS_NUM) continue;
        
        // 绘制光标
        if (item_index == cursor_settings) {
            OLED_ShowString(line_y, 1, ">");
        } else {
            OLED_ShowString(line_y, 1, " ");
        }

        // 根据索引显示内容
        switch (item_index) {
            case ITEM_SPEED:
                OLED_ShowString(line_y, 2, "Speed:");
                OLED_ShowNum(line_y, 8, PWM_BASIC, 4);
                break;
            case ITEM_LOOPS:
                OLED_ShowString(line_y, 2, "Loops:");
                OLED_ShowNum(line_y, 8, Loop_Target, 2);
                break;
            case ITEM_MAP:
                OLED_ShowString(line_y, 2, "Map:  ");
                OLED_ShowNum(line_y, 8, Map_Selection, 1);
                break;
            case ITEM_KP:
                OLED_ShowString(line_y, 2, "Kp:   ");
                // 浮点数无法直接显示，显示整数部分或扩大100倍
                // 这里显示类似 05.00 的效果 (假设Kp=5.0)
                OLED_ShowNum(line_y, 8, (int)Velcity_Kp1, 2); 
                OLED_ShowString(line_y, 10, ".");
                OLED_ShowNum(line_y, 11, (int)(Velcity_Kp1 * 100) % 100, 2);
                break;
            case ITEM_KD:
                OLED_ShowString(line_y, 2, "Kd:   ");
                OLED_ShowNum(line_y, 8, (int)Velcity_Kd1, 2);
                OLED_ShowString(line_y, 10, ".");
                OLED_ShowNum(line_y, 11, (int)(Velcity_Kd1 * 100) % 100, 2);
                break;
        }
        
        // 如果正在编辑这一项，在末尾显示 * 号
        if ((current_state == MENU_EDIT_INT || current_state == MENU_EDIT_FLOAT) && item_index == cursor_settings) {
            OLED_ShowString(line_y, 15, "*");
        }
    }
}

void Menu_Init(void) {
    cursor_main = 0;
    cursor_settings = 0;
    scroll_offset = 0;
    current_state = MENU_MAIN;
}

void Menu_Run(void) {
    uint8_t key = 0;
    uint8_t run_flag = 0;
    
    OLED_Clear();
    Show_Main_Menu();

    while (!run_flag) {
        key = Menu_GetKey();
        
        switch (current_state) {
            // ================= 主菜单 =================
            case MENU_MAIN:
                if (key == 1) { // 下
                    cursor_main++;
                    if (cursor_main > 1) cursor_main = 0;
                    Show_Main_Menu();
                }
                else if (key == 2) { // 上
                    if (cursor_main == 0) cursor_main = 1; else cursor_main--;
                    Show_Main_Menu();
                }
                else if (key == 3) { // 确认
                    if (cursor_main == 0) {
                        run_flag = 1; // 退出
                        OLED_Clear();
                    } else if (cursor_main == 1) {
                        current_state = MENU_SETTINGS;
                        cursor_settings = 0;
                        scroll_offset = 0; // 重置滚动
                        OLED_Clear();
                        Show_Settings_Menu();
                    }
                }
                break;

            // ================= 设置菜单 (滚动选择) =================
            case MENU_SETTINGS:
                if (key == 1) { // 下 (光标移动)
                    cursor_settings++;
                    if (cursor_settings >= SETTING_ITEMS_NUM) cursor_settings = 0;
                    Show_Settings_Menu();
                }
                else if (key == 2) { // 上
                    if (cursor_settings == 0) cursor_settings = SETTING_ITEMS_NUM - 1; else cursor_settings--;
                    Show_Settings_Menu();
                }
                else if (key == 3) { // 确认 (进入编辑)
                    // 判断当前选中项类型
                    switch(cursor_settings) {
                        case ITEM_SPEED: pIntVal = &PWM_BASIC; current_state = MENU_EDIT_INT; break;
                        case ITEM_LOOPS: pIntVal = &Loop_Target; current_state = MENU_EDIT_INT; break;
                        case ITEM_MAP:   pIntVal = &Map_Selection; current_state = MENU_EDIT_INT; break;
                        case ITEM_KP:    pFloatVal = &Velcity_Kp1; current_state = MENU_EDIT_FLOAT; break; // 注意: 需要 line.h 里 extern Velcity_Kp1
                        case ITEM_KD:    pFloatVal = &Velcity_Kd1; current_state = MENU_EDIT_FLOAT; break;
                    }
                    Show_Settings_Menu(); // 刷新显示 * 号
                }
                else if (key == 4) { // 返回
                    current_state = MENU_MAIN;
                    OLED_Clear();
                    Show_Main_Menu();
                }
                break;

            // ================= 编辑整数 =================
            case MENU_EDIT_INT:
                if (key == 1) { // 减
                     // 针对不同变量做特判
                    if (pIntVal == &PWM_BASIC) *pIntVal -= 100;
                    else if (pIntVal == &Map_Selection) { if(*pIntVal == 1) *pIntVal = 2; else *pIntVal = 1; } // 地图只有1和2
                    else *pIntVal -= 1;
                }
                else if (key == 2) { // 加
                    if (pIntVal == &PWM_BASIC) *pIntVal += 100;
                    else if (pIntVal == &Map_Selection) { if(*pIntVal == 1) *pIntVal = 2; else *pIntVal = 1; }
                    else *pIntVal += 1;
                }
                else if (key == 3 || key == 4) { // 确认/返回
                    current_state = MENU_SETTINGS;
                }
                Show_Settings_Menu();
                break;
            
            // ================= 编辑浮点数 =================
            case MENU_EDIT_FLOAT:
                if (key == 1) *pFloatVal -= 0.1f; // 步进 0.1
                else if (key == 2) *pFloatVal += 0.1f;
                else if (key == 3 || key == 4) current_state = MENU_SETTINGS;
                Show_Settings_Menu();
                break;
        }
    }
}
