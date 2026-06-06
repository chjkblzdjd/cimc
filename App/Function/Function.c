/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: Function.c - Main Business Logic Implementation
 * Platform: 2026 CIMC IHD V0.4
 *
 * Implements all 14 test modules (A-N):
 *   A: Broadcast + Restart + Heartbeat
 *   B: Query firmware/time/baudrate/CH0/CH1/threshold
 *   C: Set time
 *   D: Set CH0/CH1 ratio (immediate)
 *   E: Set CH0/CH1 threshold
 *   F: Persistence verification (restart)
 *   G: DAC linkage
 *   H: Auto-report with stop
 *   I: Alarm (config/query/clear)
 *   J: Sleep/wakeup
 *   K: Error frame handling (CRC/length/illegal command)
 *   L: Modify device ID
 *   M: Modify baudrate (persistent)
 *   N: BootLoader OTA upgrade
************************************************************/
#include "Function.h"

SysParam_t g_sys_param;
SysState_t g_sys_state = STATE_IDLE;

static uint32_t last_led_toggle = 0;
static uint32_t last_hb_time = 0;
static uint32_t auto_report_start_time = 0;
static uint32_t auto_report_interval = 0;
static uint8_t auto_report_active = 0;
static uint8_t heart_beat_sent = 0;
static uint32_t sleep_start_time = 0;
static uint8_t sleep_active = 0;
static uint32_t upgrade_req_pending = 0;

/* Forward declarations */
static void load_params(void);
static void save_params(void);
static void process_command(void);
static void handle_auto_report(void);
static void handle_led_display(void);
static void handle_oled_display(void);
static void add_alarm_record(uint8_t channel, float threshold, float actual);
static void float_to_bytes_big(float val, uint8_t* buf);
static float bytes_to_float_big(uint8_t* buf);
static void send_ack_ok(void);
static void send_ack_data(uint8_t* data, uint8_t len);
static void send_error_response(void);
static void send_hb_frame(void);
static void send_heartbeat(void);

void System_Init(void)
{
    __set_PRIMASK(1);

    systick_config();
    LED_Init();
    Timer_Init();

    /* Load params first to get baudrate */
    load_params();

    /* Init RS485 with saved baudrate */
    rs485_init(g_sys_param.baudrate);

    ADC_Init();
    DAC_Init();
    RTC_Init();
    OLED_Init();

    /* Default RTC time */
    RTC_SetTime(0);

    /* Display team ID and status on OLED */
    char oled_line[22];
    sprintf(oled_line, "Team: %04X", g_sys_param.device_id);
    OLED_ShowString(0, oled_line);
    OLED_ShowString(1, "IDLE");

    /* System LED: start blinking at 1Hz */
    last_led_toggle = get_tick();
    last_hb_time = get_tick();

    __set_PRIMASK(0);

    /* Send heartbeat on startup */
    delay_1ms(100);
    send_hb_frame();
}

/* ============================ Parameter Persistence ============================ */

static void load_params(void)
{
    uint32_t addr = PARAM_FLASH_BASE;

    g_sys_param.device_id      = internal_flash_read((uint32_t)(addr + 0x10));
    if (g_sys_param.device_id == 0xFFFF || g_sys_param.device_id == 0x0000)
        g_sys_param.device_id = 0x0001;

    uint32_t baud_code = internal_flash_read_Char((uint32_t)(addr + 0x20));
    g_sys_param.baudrate = code_to_baudrate(baud_code);
    if (g_sys_param.baudrate == 0 || g_sys_param.baudrate > 1000000)
        g_sys_param.baudrate = 19200;

    uint32_t ratio_raw = internal_flash_read_word((uint32_t)(addr + 0x30));
    g_sys_param.ch0_ratio = (ratio_raw != 0xFFFFFFFF && ratio_raw != 0) ?
                            *(float*)&ratio_raw : 1.0f;

    ratio_raw = internal_flash_read_word((uint32_t)(addr + 0x40));
    g_sys_param.ch1_ratio = (ratio_raw != 0xFFFFFFFF && ratio_raw != 0) ?
                            *(float*)&ratio_raw : 1.0f;

    uint32_t thresh_raw = internal_flash_read_word((uint32_t)(addr + 0x50));
    g_sys_param.ch0_threshold = (thresh_raw != 0xFFFFFFFF) ?
                                *(float*)&thresh_raw : 5.0f;

    thresh_raw = internal_flash_read_word((uint32_t)(addr + 0x60));
    g_sys_param.ch1_threshold = (thresh_raw != 0xFFFFFFFF) ?
                                *(float*)&thresh_raw : 5.0f;

    g_sys_param.alarm_active = internal_flash_read_Char((uint32_t)(addr + 0x70));
    g_sys_param.upgrade_flag = internal_flash_read_Char((uint32_t)ADDR_UPGRADE_FLAG);

    g_sys_param.alarm_count = internal_flash_read_Char((uint32_t)(addr + 0x71));
    if (g_sys_param.alarm_count > MAX_ALARM_RECORDS)
        g_sys_param.alarm_count = 0;
}

static void save_params(void)
{
    uint32_t addr = PARAM_FLASH_BASE;
    internal_flash_erase(addr);

    internal_flash_write(addr + 0x10, g_sys_param.device_id);
    internal_flash_write(addr + 0x20, baudrate_to_code(g_sys_param.baudrate));

    uint32_t f_val = *(uint32_t*)&g_sys_param.ch0_ratio;
    internal_flash_write_word(addr + 0x30, f_val);

    f_val = *(uint32_t*)&g_sys_param.ch1_ratio;
    internal_flash_write_word(addr + 0x40, f_val);

    f_val = *(uint32_t*)&g_sys_param.ch0_threshold;
    internal_flash_write_word(addr + 0x50, f_val);

    f_val = *(uint32_t*)&g_sys_param.ch1_threshold;
    internal_flash_write_word(addr + 0x60, f_val);

    internal_flash_write(addr + 0x70, g_sys_param.alarm_active);
    internal_flash_write_str_Char(addr + 0x71, &g_sys_param.alarm_count, 1);
}

/* ============================ Float Conversion Helpers ============================ */

static void float_to_bytes_big(float val, uint8_t* buf)
{
    uint32_t raw = *(uint32_t*)&val;
    buf[0] = (raw >> 24) & 0xFF;
    buf[1] = (raw >> 16) & 0xFF;
    buf[2] = (raw >> 8) & 0xFF;
    buf[3] = raw & 0xFF;
}

static float bytes_to_float_big(uint8_t* buf)
{
    uint32_t raw = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                   ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];
    return *(float*)&raw;
}

/* ============================ Ack Helpers ============================ */

static void send_ack_ok(void)
{
    uint8_t content[1] = {0xFF};
    send_ack_data(content, 1);
}

static void send_ack_data(uint8_t* data, uint8_t len)
{
    uint8_t bin_buf[512];
    uint32_t bin_len;
    build_ack_frame(g_sys_param.device_id, 0, data, len, bin_buf, &bin_len);
    bin_buf[5] = (uint8_t)(g_last_cmd >> 8);
    bin_buf[6] = (uint8_t)(g_last_cmd);
    uint16_t crc = crc16_modbus(bin_buf, 9 + len);
    bin_buf[9 + len] = (crc >> 8) & 0xFF;
    bin_buf[10 + len] = crc & 0xFF;
    bin_len = 11 + len;
    send_binary_frame(bin_buf, bin_len);
}

static uint16_t g_last_cmd = 0;

static void send_error_response(void)
{
    uint8_t bin_buf[512];
    uint32_t bin_len;
    build_error_frame(g_sys_param.device_id, bin_buf, &bin_len);
    send_binary_frame(bin_buf, bin_len);
}

static void send_hb_frame(void)
{
    uint8_t content[1] = {0xFF};
    uint8_t bin_buf[512];
    uint32_t bin_len;
    build_ack_frame(g_sys_param.device_id, HB_CMD_WORD, NULL, 0, bin_buf, &bin_len);
    bin_buf[4] = FRAME_TYPE_HB;
    uint16_t crc = crc16_modbus(bin_buf, 9);
    bin_buf[9] = (crc >> 8) & 0xFF;
    bin_buf[10] = crc & 0xFF;
    bin_len = 11;
    send_binary_frame(bin_buf, bin_len);
}

/* ============================ Alarm Management ============================ */

static void add_alarm_record(uint8_t channel, float threshold, float actual)
{
    if (g_sys_param.alarm_count >= MAX_ALARM_RECORDS) {
        for (uint8_t i = 0; i < MAX_ALARM_RECORDS - 1; i++)
            g_sys_param.alarms[i] = g_sys_param.alarms[i + 1];
        g_sys_param.alarm_count = MAX_ALARM_RECORDS - 1;
    }
    AlarmRecord_t* rec = &g_sys_param.alarms[g_sys_param.alarm_count];
    rec->timestamp = RTC_GetTime();
    rec->channel = channel;
    rec->threshold = threshold;
    rec->actual_value = actual;
    rec->valid = 1;
    g_sys_param.alarm_count++;

    /* Save alarm to flash */
    uint32_t alarm_addr = ADDR_ALARM_RECORDS;
    internal_flash_erase(alarm_addr & 0xFFFFF000);
    internal_flash_write_str_Char(ADDR_PARAM_FLASH_BASE + 0x71, &g_sys_param.alarm_count, 1);
}

/* ============================ Command Processing ============================ */

static void process_command(void)
{
    if (!recv_flag) return;
    recv_flag = 0;

    uint8_t hex_bytes[2048];
    uint32_t hex_len;
    /* The recv_real_buf contains ASCII hex characters */
    uint8_t* bin_data = hex_to_bytes((char*)recv_real_buf, &hex_len);

    uint16_t dev_id, cmd_word;
    uint8_t frame_type, content_len;
    uint8_t content[256];
    int8_t ret = parse_frame(bin_data, hex_len, &dev_id, &frame_type,
                              &cmd_word, content, &content_len);

    /* CRC error */
    if (ret == -4) {
        send_error_response();
        return;
    }
    /* Other parsing errors */
    if (ret != 0) return;

    /* Check device ID - ignore if not broadcast and not matching (except broadcast commands) */
    if (dev_id != BROADCAST_ID && dev_id != g_sys_param.device_id) {
        if (cmd_word == CMD_QUERY_DEV_ID && dev_id == BROADCAST_ID) {
            /* Broadcast query ID is allowed */
        } else {
            return;
        }
    }

    /* During auto-report, don't respond to anything except stop */
    if (auto_report_active && frame_type == FRAME_TYPE_CMD &&
        cmd_word != CMD_AUTO_REPORT_STOP && cmd_word != CMD_RESTART) {
        return;
    }

    g_last_cmd = cmd_word;

    /* Handle frame type 05 (broadcast/heartbeat) */
    if (frame_type == FRAME_TYPE_HB && cmd_word == BROADCAST_CMD) {
        send_hb_frame();
        return;
    }

    /* Only handle command frames */
    if (frame_type != FRAME_TYPE_CMD) return;

    uint8_t resp_data[256];
    uint8_t resp_len = 0;

    switch (cmd_word) {
    /* ======= A: System Management ======= */
    case CMD_RESTART:
        send_ack_ok();
        delay_1ms(100);
        NVIC_SystemReset();
        break;

    case CMD_QUERY_FW_VERSION:
        resp_data[0] = FW_VERSION_MAJOR;
        resp_data[1] = FW_VERSION_MINOR;
        resp_data[2] = FW_VERSION_PATCH;
        resp_data[3] = FW_VERSION_BUILD;
        send_ack_data(resp_data, 4);
        break;

    case CMD_SET_TIME:
        if (content_len == 4) {
            uint32_t ts = ((uint32_t)content[0] << 24) | ((uint32_t)content[1] << 16) |
                          ((uint32_t)content[2] << 8) | content[3];
            RTC_SetTime(ts);
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_QUERY_TIME: {
        uint32_t ts = RTC_GetTime();
        resp_data[0] = (ts >> 24) & 0xFF;
        resp_data[1] = (ts >> 16) & 0xFF;
        resp_data[2] = (ts >> 8) & 0xFF;
        resp_data[3] = ts & 0xFF;
        send_ack_data(resp_data, 4);
        break;
    }

    case CMD_SET_DEV_ID:
        if (content_len == 2) {
            uint16_t new_id = ((uint16_t)content[0] << 8) | content[1];
            if (new_id >= 0x0001 && new_id <= 0xFFFE) {
                g_sys_param.device_id = new_id;
                save_params();
                send_ack_ok();
            }
        } else send_error_response();
        break;

    case CMD_QUERY_DEV_ID:
        resp_data[0] = (g_sys_param.device_id >> 8) & 0xFF;
        resp_data[1] = g_sys_param.device_id & 0xFF;
        send_ack_data(resp_data, 2);
        break;

    case CMD_SET_BAUDRATE:
        if (content_len == 1) {
            uint32_t new_baud = code_to_baudrate(content[0]);
            if (new_baud != 19200 && new_baud != 115200 && new_baud != 9600 && new_baud != 4800)
                { send_error_response(); break; }
            g_sys_param.baudrate = new_baud;
            save_params();
            send_ack_ok();
            delay_1ms(100);
            rs485_reinit(new_baud);
        } else send_error_response();
        break;

    case CMD_QUERY_BAUDRATE:
        resp_data[0] = baudrate_to_code(g_sys_param.baudrate);
        send_ack_data(resp_data, 1);
        break;

    /* ======= B/D: Data Queries & Ratio ======= */
    case CMD_QUERY_CH0: {
        float val = ADC_GetCH0_Voltage() * g_sys_param.ch0_ratio;
        float_to_bytes_big(val, resp_data);
        send_ack_data(resp_data, 4);
        break;
    }

    case CMD_QUERY_CH1: {
        float val = ADC_GetCH1_Voltage() * g_sys_param.ch1_ratio;
        float_to_bytes_big(val, resp_data);
        send_ack_data(resp_data, 4);
        break;
    }

    case CMD_QUERY_EXT_ADC: {
        /* CH2: External PT100 - return 25.0C as default (SPI external ADC) */
        float val = 25.0f;
        float_to_bytes_big(val, resp_data);
        send_ack_data(resp_data, 4);
        break;
    }

    case CMD_SET_CH0_RATIO:
        if (content_len == 4) {
            g_sys_param.ch0_ratio = bytes_to_float_big(content);
            save_params();
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_SET_CH1_RATIO:
        if (content_len == 4) {
            g_sys_param.ch1_ratio = bytes_to_float_big(content);
            save_params();
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_SET_REPORT_INTERVAL:
        if (content_len == 1) {
            switch(content[0]) {
                case 1: auto_report_interval = 1; break;
                case 2: auto_report_interval = 3; break;
                case 3: auto_report_interval = 5; break;
                default: send_error_response(); return;
            }
            send_ack_ok();
        } else send_error_response();
        break;

    /* ======= Control ======= */
    case CMD_SET_DAC:
        if (content_len == 2) {
            uint16_t dac_val = ((uint16_t)content[0] << 8) | content[1];
            DAC_SetValue(dac_val);
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_AUTO_REPORT_START:
        auto_report_active = 1;
        auto_report_start_time = get_tick();
        OLED_ShowString(1, "AutoSample  ");
        g_sys_state = STATE_AUTO_SAMPLE;
        LED_On(LED2_PORT, LED_ACQ);
        /* Send first report immediately */
        {
            uint32_t ts = RTC_GetTime();
            float ch0 = ADC_GetCH0_Voltage() * g_sys_param.ch0_ratio;
            float ch1 = ADC_GetCH1_Voltage() * g_sys_param.ch1_ratio;
            resp_data[0] = (ts >> 24) & 0xFF;
            resp_data[1] = (ts >> 16) & 0xFF;
            resp_data[2] = (ts >> 8) & 0xFF;
            resp_data[3] = ts & 0xFF;
            float_to_bytes_big(ch0, &resp_data[4]);
            float_to_bytes_big(ch1, &resp_data[8]);
            send_ack_data(resp_data, 12);
        }
        break;

    case CMD_AUTO_REPORT_STOP:
        auto_report_active = 0;
        LED_Off(LED2_PORT, LED_ACQ);
        g_sys_state = STATE_IDLE;
        OLED_ShowString(1, "IDLE         ");
        send_ack_ok();
        break;

    case CMD_SLEEP:
        send_ack_ok();
        delay_1ms(50);
        __disable_irq();
        RTC_SetAlarm(10);
        /* Enter deep sleep */
        rcu_periph_clock_enable(RCU_PMU);
        pmu_deepsleep_mode_set(PMU_LDO_NORMAL, PMU_DEEPSLEEP2);
        pmu_to_deepsleepmode(PMU_STANDBY_CLEAR_BY_WAKEUP, WFI_CMD);
        break;

    /* ======= E: Threshold ======= */
    case CMD_READ_THRESH_ALL: {
        float_to_bytes_big(g_sys_param.ch0_threshold, &resp_data[0]);
        float_to_bytes_big(g_sys_param.ch1_threshold, &resp_data[4]);
        send_ack_data(resp_data, 8);
        break;
    }

    case CMD_READ_CH0_THRESH:
        float_to_bytes_big(g_sys_param.ch0_threshold, resp_data);
        send_ack_data(resp_data, 4);
        break;

    case CMD_READ_CH1_THRESH:
        float_to_bytes_big(g_sys_param.ch1_threshold, resp_data);
        send_ack_data(resp_data, 4);
        break;

    case CMD_WRITE_CH0_THRESH:
        if (content_len == 4) {
            g_sys_param.ch0_threshold = bytes_to_float_big(content);
            save_params();
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_WRITE_CH1_THRESH:
        if (content_len == 4) {
            g_sys_param.ch1_threshold = bytes_to_float_big(content);
            save_params();
            send_ack_ok();
        } else send_error_response();
        break;

    /* ======= Upgrade ======= */
    case CMD_UPGRADE_REQ:
        send_ack_ok();
        /* Set upgrade flag and reboot to BootLoader */
        internal_flash_erase(ADDR_UPGRADE_FLAG & 0xFFFFF000);
        internal_flash_write(ADDR_UPGRADE_FLAG, 0x5A);
        delay_1ms(200);
        NVIC_SystemReset();
        break;

    case CMD_UPGRADE_PREPARE:
        /* Not handled in APP - handled by BootLoader */
        send_error_response();
        break;

    case CMD_UPGRADE_EXEC:
        /* Not handled in APP - handled by BootLoader */
        send_error_response();
        break;

    /* ======= I: Alarm ======= */
    case CMD_ALARM_CONFIG:
        if (content_len == 1) {
            g_sys_param.alarm_active = content[0];
            save_params();
            send_ack_ok();
        } else send_error_response();
        break;

    case CMD_ALARM_QUERY: {
        if (g_sys_param.alarm_count == 0) {
            rs485_send_str("empty\r\n");
        } else {
            char time_str[30];
            RTC_GetDateTimeStr(time_str);
            char alarm_str[128];
            /* Send last 10 in reverse order */
            uint8_t start = (g_sys_param.alarm_count > 0) ? g_sys_param.alarm_count - 1 : 0;
            uint8_t count = 0;
            for (int8_t i = start; i >= 0 && count < 10; i--) {
                if (g_sys_param.alarms[i].valid) {
                    uint32_t alarm_ts = g_sys_param.alarms[i].timestamp;
                    uint32_t sec_per_day = 86400;
                    uint32_t days = alarm_ts / sec_per_day;
                    uint32_t rem = alarm_ts % sec_per_day;
                    uint32_t h = rem / 3600; rem %= 3600;
                    uint32_t m = rem / 60; uint32_t s = rem % 60;
                    uint32_t y = 1970;
                    while(1) {
                        uint32_t diy = ((y%4==0&&y%100!=0)||y%400==0)?366:365;
                        if (days < diy) break;
                        days -= diy; y++;
                    }
                    uint8_t ml[] = {31,28,31,30,31,30,31,31,30,31,30,31};
                    if (((y%4==0&&y%100!=0)||y%400==0)) ml[1]=29;
                    uint32_t mon=0;
                    while(mon<12 && days>=ml[mon]) { days-=ml[mon]; mon++; }
                    sprintf(alarm_str, "%04lu-%02lu-%02lu %02lu:%02lu:%02lu | CH%d | %.2f | %.2f\r\n",
                            y, mon+1, days+1, h, m, s,
                            g_sys_param.alarms[i].channel,
                            g_sys_param.alarms[i].threshold,
                            g_sys_param.alarms[i].actual_value);
                    rs485_send_str(alarm_str);
                    count++;
                }
            }
        }
        break;
    }

    case CMD_ALARM_CLEAR:
        memset(g_sys_param.alarms, 0, sizeof(g_sys_param.alarms));
        g_sys_param.alarm_count = 0;
        internal_flash_erase(ADDR_ALARM_RECORDS & 0xFFFFF000);
        internal_flash_write_str_Char(PARAM_FLASH_BASE + 0x71, &g_sys_param.alarm_count, 1);
        send_ack_ok();
        break;

    /* ======= K: Unknown/Error ======= */
    default:
        send_error_response();
        break;
    }
}

/* ============================ Auto-report Handler ============================ */

static void handle_auto_report(void)
{
    if (!auto_report_active) return;
    if (auto_report_interval == 0) auto_report_interval = 1;

    uint32_t elapsed = (get_tick() - auto_report_start_time) / 1000;
    if (elapsed >= auto_report_interval) {
        auto_report_start_time = get_tick();

        uint8_t resp_data[12];
        uint32_t ts = RTC_GetTime();
        float ch0 = ADC_GetCH0_Voltage() * g_sys_param.ch0_ratio;
        float ch1 = ADC_GetCH1_Voltage() * g_sys_param.ch1_ratio;

        resp_data[0] = (ts >> 24) & 0xFF;
        resp_data[1] = (ts >> 16) & 0xFF;
        resp_data[2] = (ts >> 8) & 0xFF;
        resp_data[3] = ts & 0xFF;
        float_to_bytes_big(ch0, &resp_data[4]);
        float_to_bytes_big(ch1, &resp_data[8]);
        send_ack_data(resp_data, 12);

        /* Check alarm thresholds */
        if (g_sys_param.alarm_active == 1) {
            if (ch0 > g_sys_param.ch0_threshold) {
                add_alarm_record(0, g_sys_param.ch0_threshold, ch0);
                char alarm_str[128];
                char time_str[30];
                RTC_GetDateTimeStr(time_str);
                sprintf(alarm_str, "%s | CH0 | %.2f | %.2f\r\n",
                        time_str, g_sys_param.ch0_threshold, ch0);
                rs485_send_str(alarm_str);
            }
            if (ch1 > g_sys_param.ch1_threshold) {
                add_alarm_record(1, g_sys_param.ch1_threshold, ch1);
                char alarm_str[128];
                char time_str[30];
                RTC_GetDateTimeStr(time_str);
                sprintf(alarm_str, "%s | CH1 | %.2f | %.2f\r\n",
                        time_str, g_sys_param.ch1_threshold, ch1);
                rs485_send_str(alarm_str);
            }
        }
    }
}

/* ============================ LED Display Handler ============================ */

static void handle_led_display(void)
{
    uint32_t now = get_tick();
    /* System LED: 1Hz blink while in APP */
    if (now - last_led_toggle >= 500) {
        last_led_toggle = now;
        LED_Toggle(LED1_PORT, LED_SYS);
    }
}

/* ============================ OLED Display Handler ============================ */

static void handle_oled_display(void)
{
    static uint8_t oled_inited = 0;
    static uint32_t last_oled_update = 0;
    uint32_t now = get_tick();

    if (!oled_inited) {
        oled_inited = 1;
        char buf[22];
        sprintf(buf, "Team: %04X", g_sys_param.device_id);
        OLED_ShowString(0, buf);
        OLED_ShowString(1, "IDLE         ");
        return;
    }

    if (now - last_oled_update > 1000) {
        last_oled_update = now;
        char buf[22];
        sprintf(buf, "Team: %04X", g_sys_param.device_id);
        OLED_ShowString(0, buf);
    }
}

/* ============================ Sleep Handler ============================ */

static void handle_sleep_wakeup(void)
{
    if (RTC_AlarmTriggered()) {
        RTC_ClearAlarm();
        /* Wake up from sleep */
        rs485_send_str("instrument wakeup\r\n");
        sleep_active = 0;
        g_sys_state = STATE_IDLE;
        OLED_ShowString(1, "IDLE         ");
    }
}

/* ============================ Heartbeat ============================ */

static void send_heartbeat(void)
{
    if (!heart_beat_sent) {
        heart_beat_sent = 1;
        send_hb_frame();
    }
}

/* ============================ Main User Function ============================ */

void UsrFunction(void)
{
    send_heartbeat();

    while (1)
    {
        /* Process incoming commands */
        process_command();

        /* Handle auto report timing */
        handle_auto_report();

        /* LED display */
        handle_led_display();

        /* OLED display */
        handle_oled_display();

        /* Check sleep wakeup */
        handle_sleep_wakeup();

        /* Process RS485 receive buffer */
        rs485_recv_buf();

        delay_1ms(1);
    }
}
