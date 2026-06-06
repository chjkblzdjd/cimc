/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: protocol.h - Communication Protocol for APP
 * Platform: 2026 CIMC IHD V0.4
 *
 * Frame format (ASCII hex transmission):
 *   [Start 2B][DevID 2B][Type 1B][Cmd 2B][Len 1B][Ver 1B][Content NB][CRC16 2B][End 2B]
 *   Start: 0xA5B6, End: 0xB6A5
 *
 * Command categories:
 *   0x01: System management (restart, firmware ver, time, ID, baudrate)
 *   0x02: Data (CH0/CH1 query, ratio set, interval set)
 *   0x03: Control (DAC, auto-report start/stop, sleep)
 *   0x04: Parameter config (threshold read/write)
 *   0x05: System upgrade (upgrade request/prepare/execute)
 *   0x06: Alarm & log (alarm config, query, clear)
************************************************************/
#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#include "HeaderFiles.h"

#define FRAME_HEAD          0xA5B6
#define FRAME_TAIL          0xB6A5
#define FRAME_TYPE_CMD      0x01
#define FRAME_TYPE_ACK      0x02
#define FRAME_TYPE_HB       0x05
#define FRAME_TYPE_ERR      0xFF
#define PROTOCOL_VERSION    0x02
#define BROADCAST_ID        0xFFFF

/* Command words */
#define CMD_RESTART           0x0101
#define CMD_QUERY_FW_VERSION  0x0104
#define CMD_SET_TIME          0x0105
#define CMD_QUERY_TIME        0x0106
#define CMD_SET_DEV_ID        0x01A1
#define CMD_SET_BAUDRATE      0x01A2
#define CMD_QUERY_DEV_ID      0x0111
#define CMD_QUERY_BAUDRATE    0x0112

#define CMD_QUERY_CH0         0x0201
#define CMD_QUERY_CH1         0x0202
#define CMD_QUERY_EXT_ADC     0x0221
#define CMD_SET_CH0_RATIO     0x0241
#define CMD_SET_CH1_RATIO     0x0242
#define CMD_SET_REPORT_INTERVAL 0x0261

#define CMD_SET_DAC           0x0301
#define CMD_AUTO_REPORT_START 0x0302
#define CMD_AUTO_REPORT_STOP  0x0303
#define CMD_SLEEP             0x03AA

#define CMD_READ_THRESH_ALL   0x0400
#define CMD_READ_CH0_THRESH   0x0401
#define CMD_READ_CH1_THRESH   0x0402
#define CMD_WRITE_CH0_THRESH  0x0411
#define CMD_WRITE_CH1_THRESH  0x0412

#define CMD_UPGRADE_REQ       0x0501
#define CMD_UPGRADE_PREPARE   0x0502
#define CMD_UPGRADE_EXEC      0x0503

#define CMD_ALARM_CONFIG      0x0601
#define CMD_ALARM_QUERY       0x0602
#define CMD_ALARM_CLEAR       0x0603

#define HB_CMD_WORD           0x8888
#define BROADCAST_CMD         0xFFFF
#define ERR_CMD_WORD          0xEEEE

/* Baudrate mapping */
#define BAUD_4800   11
#define BAUD_9600   12
#define BAUD_19200  13
#define BAUD_115200 14

uint16_t crc16_modbus(uint8_t* data, uint32_t len);
void bytes_to_hex(uint8_t* data, uint32_t len, char* hex_out);
uint8_t* hex_to_bytes(const char* hex_str, uint32_t* out_len);
int8_t parse_frame(uint8_t* buf, uint32_t len, uint16_t* dev_id,
                   uint8_t* frame_type, uint16_t* cmd_word,
                   uint8_t* content, uint8_t* content_len);
void build_ack_frame(uint16_t dev_id, uint16_t cmd_word,
                     uint8_t* content, uint8_t content_len,
                     uint8_t* out_buf, uint32_t* out_len);
uint32_t build_ack_ascii(uint16_t dev_id, uint16_t cmd_word,
                         uint8_t* content, uint8_t content_len,
                         char* out_str);
void build_error_frame(uint16_t dev_id, uint8_t* out_buf, uint32_t* out_len);
void send_binary_frame(uint8_t* bin_frame, uint32_t bin_len);
uint32_t baudrate_to_code(uint32_t baud);
uint32_t code_to_baudrate(uint8_t code);

extern uint32_t g_recv_bin_size;
extern uint8_t g_recv_bin_data[128*1024];

#endif
