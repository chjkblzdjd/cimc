/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: Function.c
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#include "Function.h"
#include "usart.h"
#include "LED.h"
#include "bootloader.h"

void System_Init(void)
{
    systick_config();
}

void UsrFunction(void)
{
    bootloader_main();
    while(1) {
        delay_1ms(1000);
    }
}
