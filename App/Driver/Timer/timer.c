/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: timer.c - Timer2 Driver for periodic interrupts
 * Auto-report timing, LED blink timing, etc.
************************************************************/
#include "timer.h"

__IO uint32_t g_timer_tick = 0;
static uint32_t timer_interval = 0;

void Timer_Init(void)
{
    rcu_periph_clock_enable(RCU_TIMER2);

    timer_deinit(TIMER2);
    timer_parameter_struct timer_initpara;
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler = 24000 - 1;
    timer_initpara.period = 100 - 1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER2, &timer_initpara);

    timer_interrupt_enable(TIMER2, TIMER_INT_UP);
    nvic_irq_enable(TIMER2_IRQn, 2, 2);

    timer_enable(TIMER2);
}

void Timer_Start(uint32_t interval_ms)
{
    timer_interval = interval_ms;
    g_timer_tick = 0;
}

void Timer_Stop(void)
{
    timer_interval = 0;
    g_timer_tick = 0;
}

uint8_t Timer_CheckElapsed(void)
{
    if (timer_interval > 0 && g_timer_tick >= timer_interval) {
        g_timer_tick = 0;
        return 1;
    }
    return 0;
}

void TIMER2_IRQHandler(void)
{
    if (timer_interrupt_flag_get(TIMER2, TIMER_INT_FLAG_UP) != RESET) {
        timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_UP);
        g_timer_tick++;
    }
}
