/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: systick.c
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#include "systick.h"

static __IO uint32_t delay_tick = 0;

void systick_config(void)
{
    if (SysTick_Config(SystemCoreClock / 1000U)) {
        while(1);
    }
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

void delay_1ms(uint32_t count)
{
    delay_tick = count;
    while(delay_tick != 0);
}

void delay_decreament(void)
{
    if (delay_tick > 0) {
        delay_tick--;
    }
}

void SysTick_Handler(void)
{
    delay_decreament();
}
