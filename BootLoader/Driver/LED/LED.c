/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: LED.c
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#include "LED.h"

void LED_Init(void)
{
    rcu_periph_clock_enable(LED_RCU);

    gpio_mode_set(LED1_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, LED1_PIN);
    gpio_output_options_set(LED1_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, LED1_PIN);
    gpio_bit_reset(LED1_PORT, LED1_PIN);

    gpio_mode_set(LED2_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, LED2_PIN | LED3_PIN | LED4_PIN);
    gpio_output_options_set(LED2_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, LED2_PIN | LED3_PIN | LED4_PIN);
    gpio_bit_reset(LED2_PORT, LED2_PIN | LED3_PIN | LED4_PIN);
}

void LED_On(uint32_t gpio_periph, uint32_t pin)
{
    gpio_bit_set(gpio_periph, pin);
}

void LED_Off(uint32_t gpio_periph, uint32_t pin)
{
    gpio_bit_reset(gpio_periph, pin);
}

void LED_Toggle(uint32_t gpio_periph, uint32_t pin)
{
    gpio_bit_toggle(gpio_periph, pin);
}
