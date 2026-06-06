/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: dac.h - DAC Driver
 * Platform: 2026 CIMC IHD V0.4
 * DAC0 output: PA4 (connect jumper to PC1 for readback)
************************************************************/
#ifndef __DAC_H
#define __DAC_H
#include "HeaderFiles.h"

void DAC_Init(void);
void DAC_SetValue(uint16_t value);
uint16_t DAC_GetValue(void);
#endif
