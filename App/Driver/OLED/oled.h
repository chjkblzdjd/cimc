/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: oled.h - OLED Driver (I2C)
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __OLED_H
#define __OLED_H
#include "HeaderFiles.h"

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(uint8_t line, const char* str);
void OLED_Display(void);
void OLED_Display_On(void);
void OLED_Display_Off(void);
#endif
