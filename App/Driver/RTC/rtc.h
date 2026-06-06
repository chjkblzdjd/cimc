/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: rtc.h - RTC Driver for timekeeping and sleep wakeup
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __RTC_H
#define __RTC_H
#include "HeaderFiles.h"

void RTC_Init(void);
void RTC_SetTime(uint32_t utc_timestamp);
uint32_t RTC_GetTime(void);
void RTC_SetAlarm(uint32_t seconds_from_now);
void RTC_GetDateTimeStr(char* buf);
uint8_t RTC_AlarmTriggered(void);
void RTC_ClearAlarm(void);
#endif
