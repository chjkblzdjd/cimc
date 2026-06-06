/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: adc.c - ADC Driver Implementation
 * CH0: ADC01 Channel 2 (PC2) - potentiometer voltage
 * CH1: ADC01 Channel 1 (PC1) - DAC readback (PA4 jumpered to PC1)
************************************************************/
#include "adc.h"

void ADC_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC0);

    /* PC1 = CH1 (DAC readback), PC2 = CH0 (potentiometer) */
    gpio_mode_set(GPIOC, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_1 | GPIO_PIN_2);

    adc_deinit();
    adc_clock_config(ADC_ADCCK_PCLK2_DIV4);
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 2);

    adc_regular_channel_config(ADC0, 0, ADC_CHANNEL_12, ADC_SAMPLETIME_480);
    adc_regular_channel_config(ADC0, 1, ADC_CHANNEL_11, ADC_SAMPLETIME_480);

    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);

    adc_enable(ADC0);
    delay_1ms(1);
    adc_calibration_enable(ADC0);
}

uint16_t ADC_GetCH0(void)
{
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
    while(!adc_flag_get(ADC0, ADC_FLAG_EOC));
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    uint16_t val_ch1 = adc_regular_data_read(ADC0);
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
    while(!adc_flag_get(ADC0, ADC_FLAG_EOC));
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    return adc_regular_data_read(ADC0);
}

uint16_t ADC_GetCH1(void)
{
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
    while(!adc_flag_get(ADC0, ADC_FLAG_EOC));
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    return adc_regular_data_read(ADC0);
}

float ADC_GetCH0_Voltage(void)
{
    return (ADC_GetCH0() * 3.3f) / 4096.0f;
}

float ADC_GetCH1_Voltage(void)
{
    return (ADC_GetCH1() * 3.3f) / 4096.0f;
}
