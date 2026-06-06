/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: adc.h - ADC Driver for CH0 (potentiometer) and CH1 (DAC readback)
 * Platform: 2026 CIMC IHD V0.4
 * CH0: ADC0 channel ? (potentiometer on board)
 * CH1: ADC0 channel ? (DAC readback PA4->PC1)
 * PT100: External ADC via SPI (AD3334/AD3330)
************************************************************/
#ifndef __ADC_H
#define __ADC_H
#include "HeaderFiles.h"

void ADC_Init(void);
uint16_t ADC_GetCH0(void);
uint16_t ADC_GetCH1(void);
float ADC_GetCH0_Voltage(void);
float ADC_GetCH1_Voltage(void);
#endif
