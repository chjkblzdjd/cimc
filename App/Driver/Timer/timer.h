/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: timer.h - Timer Driver for periodic tasks
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __TIMER_H
#define __TIMER_H
#include "HeaderFiles.h"

void Timer_Init(void);
void Timer_Start(uint32_t interval_ms);
void Timer_Stop(void);
uint8_t Timer_CheckElapsed(void);

extern __IO uint32_t g_timer_tick;

#endif
