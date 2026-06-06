/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: LED.h
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __LED_H
#define __LED_H

#include "HeaderFiles.h"

#define LED1_PORT GPIOA
#define LED1_PIN  GPIO_PIN_4
#define LED2_PORT GPIOA
#define LED2_PIN  GPIO_PIN_5
#define LED3_PORT GPIOA
#define LED3_PIN  GPIO_PIN_6
#define LED4_PORT GPIOA
#define LED4_PIN  GPIO_PIN_7

#define LED_RCU  RCU_GPIOA

#define LED_SYS   LED1_PIN
#define LED_ACQ   LED2_PIN

void LED_Init(void);
void LED_On(uint32_t gpio_periph, uint32_t pin);
void LED_Off(uint32_t gpio_periph, uint32_t pin);
void LED_Toggle(uint32_t gpio_periph, uint32_t pin);

#endif
