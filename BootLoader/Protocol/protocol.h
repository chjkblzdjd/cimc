/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: protocol.h - Communication Protocol (BootLoader)
 * Platform: 2026 CIMC IHD V0.4
************************************************************/
#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#include "HeaderFiles.h"

#define FRAME_HEAD      0xA5B6
#define FRAME_TAIL      0xB6A5
#define FRAME_TYPE_CMD  0x01
#define FRAME_TYPE_ACK  0x02
#define FRAME_TYPE_HB   0x05
#define FRAME_TYPE_ERR  0xFF
#define PROTOCOL_VERSION 0x02
#define MAGIC_WORD      0x5AA5C33C
#define DEFAULT_DEV_ID  0x0001
#define SLICE_SIZE      256

#define CMD_UPGRADE_REQ     0x0501
#define CMD_UPGRADE_PREPARE 0x0502
#define CMD_UPGRADE_EXEC    0x0503

uint16_t crc16_modbus(uint8_t* data, uint32_t len);
uint8_t* hex_to_bytes(const char* hex_str, uint32_t* out_len);
void bytes_to_hex(uint8_t* data, uint32_t len, char* hex_out);
int8_t parse_frame(uint8_t* buf, uint32_t len, uint16_t* dev_id,
                   uint8_t* frame_type, uint16_t* cmd_word,
                   uint8_t* content, uint8_t* content_len);
void build_ack_frame(uint16_t dev_id, uint16_t cmd_word,
                     uint8_t* content, uint8_t content_len,
                     uint8_t* out_buf, uint32_t* out_len);
void build_error_frame(uint16_t dev_id, uint8_t* out_buf, uint32_t* out_len);
void send_ascii_frame(uint8_t* bin_frame, uint32_t bin_len);

extern uint32_t g_recv_bin_size;
extern uint8_t g_recv_bin_data[128*1024];

#endif
