/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: dac.c - DAC Driver Implementation
 * DAC0: PA4 output, range 0-4095
************************************************************/
#include "dac.h"

static uint16_t dac_cur_value = 0;

void DAC_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);

    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_4);

    dac_deinit();
    dac_trigger_disable(DAC0);
    dac_wave_mode_config(DAC0, DAC_WAVE_DISABLE);
    dac_output_buffer_enable(DAC0);
    dac_enable(DAC0);
    dac_data_set(DAC0, DAC_ALIGN_12B_R, 0);
    dac_cur_value = 0;
}

void DAC_SetValue(uint16_t value)
{
    if (value > 4095) value = 4095;
    dac_data_set(DAC0, DAC_ALIGN_12B_R, value);
    dac_cur_value = value;
}

uint16_t DAC_GetValue(void) { return dac_cur_value; }
