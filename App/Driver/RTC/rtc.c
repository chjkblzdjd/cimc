/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: rtc.c - RTC Driver Implementation
 * Uses LSE (32.768KHz) or LSI
************************************************************/
#include "rtc.h"

static uint32_t rtc_base_time = 0;
static uint8_t alarm_triggered = 0;

void RTC_Init(void)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    /* Enable LSE if available, otherwise use LSI */
    rcu_osci_on(RCU_LSI);
    rcu_osci_stab_wait(RCU_LSI);
    rcu_rtc_clock_config(RCU_RTCSRC_LSI);
    rcu_periph_clock_enable(RCU_RTC);

    rtc_register_sync_wait();
    rtc_lwoff_wait();

    rtc_parameter_struct rtc_initpara;
    rtc_struct_para_init(&rtc_initpara);
    rtc_initpara.factor_asyn = 0x7F;
    rtc_initpara.factor_syn = 0xFF;
    rtc_initpara.display_format = RTC_24HOUR;
    rtc_init(&rtc_initpara);

    rtc_interrupt_enable(RTC_INT_ALARM0);
    nvic_irq_enable(RTC_Alarm_IRQn, 2, 2);
}

void RTC_SetTime(uint32_t utc_timestamp)
{
    rtc_base_time = utc_timestamp;
}

uint32_t RTC_GetTime(void)
{
    return rtc_base_time + (g_sys_tick / 1000);
}

void RTC_SetAlarm(uint32_t seconds_from_now)
{
    uint32_t now_sec = RTC_GetTime();
    uint32_t alarm_sec = now_sec + seconds_from_now;

    uint32_t s = rtc_counter_get();
    uint32_t alarm_cnt = s + seconds_from_now;

    rtc_alarm_disable(RTC_ALARM0);
    rtc_alarm_config(RTC_ALARM0, RTC_ALARM_WHEN_SECOND, alarm_cnt);
    rtc_alarm_enable(RTC_ALARM0);
    rtc_interrupt_enable(RTC_INT_ALARM0);

    alarm_triggered = 0;
}

uint8_t RTC_AlarmTriggered(void)
{
    return alarm_triggered;
}

void RTC_ClearAlarm(void)
{
    alarm_triggered = 0;
    rtc_alarm_disable(RTC_ALARM0);
    rtc_flag_clear(RTC_FLAG_ALARM0);
}

void RTC_GetDateTimeStr(char* buf)
{
    uint32_t t = RTC_GetTime();
    uint32_t sec_per_day = 86400;
    uint32_t days = t / sec_per_day;
    uint32_t remaining = t % sec_per_day;
    uint32_t h = remaining / 3600;
    remaining %= 3600;
    uint32_t m = remaining / 60;
    uint32_t s = remaining % 60;

    uint32_t y = 1970;
    while (1) {
        uint32_t days_in_year = ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 366 : 365;
        if (days < days_in_year) break;
        days -= days_in_year;
        y++;
    }
    uint8_t month_len[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) month_len[1] = 29;
    uint32_t mon = 0;
    while (mon < 12 && days >= month_len[mon]) {
        days -= month_len[mon];
        mon++;
    }
    sprintf(buf, "%04lu-%02lu-%02lu %02lu:%02lu:%02lu",
            y, mon+1, days+1, h, m, s);
}

void RTC_Alarm_IRQHandler(void)
{
    if (rtc_flag_get(RTC_FLAG_ALARM0) != RESET) {
        rtc_flag_clear(RTC_FLAG_ALARM0);
        alarm_triggered = 1;
    }
}
