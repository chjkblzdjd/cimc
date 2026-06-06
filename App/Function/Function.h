/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: Function.h - Main Business Logic
 * Platform: 2026 CIMC IHD V0.4
 * Firmware Version: 2.0.1.0
************************************************************/
#ifndef __FUNCTION_H
#define __FUNCTION_H

#include "HeaderFiles.h"
#include "LED.h"
#include "usart.h"
#include "rom.h"
#include "adc.h"
#include "dac.h"
#include "rtc.h"
#include "oled.h"
#include "timer.h"
#include "protocol.h"

/* Flash parameter addresses */
#define PARAM_FLASH_BASE      0x08010000
#define PARAM_PAGE_SIZE       0x1000

#define ADDR_UPGRADE_FLAG     0x08010000
#define ADDR_DEV_ID           0x08010010
#define ADDR_BAUDRATE         0x08010020
#define ADDR_CH0_RATIO        0x08010030
#define ADDR_CH1_RATIO        0x08010040
#define ADDR_CH0_THRESHOLD    0x08010050
#define ADDR_CH1_THRESHOLD    0x08010060
#define ADDR_ALARM_ACTIVE     0x08010070
#define ADDR_ALARM_RECORDS    0x08010200
#define ADDR_PARAM_CRC        0x08010FF0

#define MAX_ALARM_RECORDS     10
#define ALARM_RECORD_SIZE     80

#define FW_VERSION_MAJOR      2
#define FW_VERSION_MINOR      0
#define FW_VERSION_PATCH      1
#define FW_VERSION_BUILD      0

#define APP_FLASH_BASE        0x08011000

/* System states */
typedef enum {
    STATE_IDLE = 0,
    STATE_AUTO_SAMPLE,
    STATE_SLEEP,
    STATE_BOOTLOADER
} SysState_t;

/* Alarm record */
typedef struct {
    uint32_t timestamp;
    uint8_t channel;
    float threshold;
    float actual_value;
    uint8_t valid;
} AlarmRecord_t;

/* System parameters */
typedef struct {
    uint16_t device_id;
    uint32_t baudrate;
    float ch0_ratio;
    float ch1_ratio;
    float ch0_threshold;
    float ch1_threshold;
    uint8_t alarm_active;
    uint8_t upgrade_flag;
    uint32_t param_crc;
    AlarmRecord_t alarms[MAX_ALARM_RECORDS];
    uint8_t alarm_count;
} SysParam_t;

extern SysParam_t g_sys_param;
extern SysState_t g_sys_state;

void System_Init(void);
void UsrFunction(void);

#endif
