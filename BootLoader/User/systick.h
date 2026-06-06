/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: systick.h
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "HeaderFiles.h"

void systick_config(void);
void delay_1ms(uint32_t count);
void delay_decreament(void);

#endif
