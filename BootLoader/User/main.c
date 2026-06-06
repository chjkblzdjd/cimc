/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: main.c - BootLoader Main Entry
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#include "HeaderFiles.h"
#include "Function.h"

int main(void)
{
    System_Init();
    UsrFunction();
}
