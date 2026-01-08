#ifndef __OLED_H
#define __OLED_H

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);															//显示字符									输入：（行，列，字符）
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);													//显示字符串								输入：（行，列，字符串）
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);					//显示一串无符号数字				输入：（行，列，数字，数字位数）
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);			//显示一串有符号的数字			输入：（行，列，数字，数字位数）
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);				//显示十六进制数字					输入：（行，列，数字，对应十六进制位数）
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);				//显示二进制数字						输入：（行，列，数字，对应二进制位数）

#endif
