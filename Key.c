#include "key.h"

void key_init(void){
	  GPIO_InitTypeDef GPIO_InitStructure;            //定义结构体GPIO_InitStructure
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE); // 使能PD端口时钟 
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_11| GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_10;	  //PD10 PD11 PD12 PD13 
	 GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IPU;		//上拉输入
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  //IO口速度
	GPIO_Init(GPIOD, &GPIO_InitStructure);          //GBIOD初始化 
}
void oledshow_key(int line){
	OLED_ShowNum(line, 7,KEY0, 1);
	OLED_ShowNum(line, 6,KEY1, 1);
	OLED_ShowNum(line, 5,KEY2, 1);
	OLED_ShowNum(line, 4,KEY3, 1);
	OLED_ShowNum(line+1, 1, ScanKey(), 1);
}

char ScanKey(void){
	static char key_num;
	key_num= '0';
	if(KEY0==0){key_num= 'a'; OLED_ShowNum(2, 7, 1, 1);}
	if(KEY1==0){key_num= 'b'; OLED_ShowNum(2, 7, 2, 1);}
	if(KEY2==0){key_num= 'c'; OLED_ShowNum(2, 7, 3, 1);}
	if(KEY3==0){key_num= 'd'; OLED_ShowNum(2, 7, 4, 1);}
	return key_num;
}
