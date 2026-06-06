#ifndef __SYSTICK_H
#define __SYSTICK_H
#include "HeaderFiles.h"

void systick_config(void);
void delay_1ms(uint32_t count);
void delay_decreament(void);
uint32_t get_tick(void);

extern __IO uint32_t g_sys_tick;

#endif
