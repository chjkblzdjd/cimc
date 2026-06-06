/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: bootloader.h - BootLoader upgrade logic
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __BOOTLOADER_H
#define __BOOTLOADER_H

#include "HeaderFiles.h"

#include "rom.h"
#include "usart.h"
#include "protocol.h"
#include "LED.h"

#define BOOT_CONFIG_ADDR    0x08010000
#define APP_START_ADDR      0x08011000
#define APP_BACKUP_ADDR     0x08031000
#define FW_CACHE_ADDR       0x08051000
#define BOOT_START_ADDR     0x08000000
#define BOOT_SIZE           0x10000

#define PARAM_BOOT_FLAG_ADDR   0x08010000
#define PARAM_DEV_ID_ADDR      0x08010010
#define PARAM_BAUDRATE_ADDR    0x08010020
#define PARAM_CH0_RATIO_ADDR   0x08010030
#define PARAM_CH1_RATIO_ADDR   0x08010040
#define PARAM_CH0_THRES_ADDR   0x08010050
#define PARAM_CH1_THRES_ADDR   0x08010060
#define PARAM_ALARM_ADDR       0x08010200
#define PARAM_CRC_ADDR         0x08010FF0

typedef void (*pFunction)(void);

void bootloader_main(void);
void mcu_software_reset(void);
void iap_load_app(uint32_t appxaddr);
void jump_to_app(void);

#endif
