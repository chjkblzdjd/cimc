/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: spi.h - SPI Driver for External Flash/ADC
 * Platform: 2026 CIMC IHD V0.4
 * SPI2: PB13(SCK), PB14(MISO), PB15(MOSI)
************************************************************/
#ifndef __SPI_H
#define __SPI_H
#include "HeaderFiles.h"

void SPI_Flash_Init(void);
uint8_t SPI_Flash_ReadWriteByte(uint8_t data);
void SPI_Flash_ChipSelect(uint8_t enable);
#endif
