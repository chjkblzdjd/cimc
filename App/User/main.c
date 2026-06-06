/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: main.c - APP Main Entry
 * Platform: 2026 CIMC IHD V0.4
 * Firmware Version: 2.0.1.0
************************************************************/
#include "HeaderFiles.h"
#include "Function.h"

int main(void)
{
    SCB->VTOR = APP_FLASH_BASE;
    System_Init();
    UsrFunction();
}
