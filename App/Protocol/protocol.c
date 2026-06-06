/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: protocol.c - Communication Protocol Implementation
 * Platform: 2026 CIMC IHD V0.4
 *
 * All frames are transmitted as ASCII hex strings over RS485.
 * CRC-16-Modbus is used for error detection.
************************************************************/
#include "protocol.h"
#include "usart.h"

uint32_t g_recv_bin_size = 0;
uint8_t g_recv_bin_data[128 * 1024] = {0};

static const uint16_t crc16_table[256] = {
    0x0000,0xC0C1,0xC181,0x0140,0xC301,0x03C0,0x0280,0xC241,
    0xC601,0x06C0,0x0780,0xC741,0x0500,0xC5C1,0xC481,0x0440,
    0xCC01,0x0CC0,0x0D80,0xCD41,0x0F00,0xCFC1,0xCE81,0x0E40,
    0x0A00,0xCAC1,0xCB81,0x0B40,0xC901,0x09C0,0x0880,0xC841,
    0xD801,0x18C0,0x1980,0xD941,0x1B00,0xDBC1,0xDA81,0x1A40,
    0x1E00,0xDEC1,0xDF81,0x1F40,0xDD01,0x1DC0,0x1C80,0xDC41,
    0x1400,0xD4C1,0xD581,0x1540,0xD701,0x17C0,0x1680,0xD641,
    0xD201,0x12C0,0x1380,0xD341,0x1100,0xD1C1,0xD081,0x1040,
    0xF001,0x30C0,0x3180,0xF141,0x3300,0xF3C1,0xF281,0x3240,
    0x3600,0xF6C1,0xF781,0x3740,0xF501,0x35C0,0x3480,0xF441,
    0x3C00,0xFCC1,0xFD81,0x3D40,0xFF01,0x3FC0,0x3E80,0xFE41,
    0xFA01,0x3AC0,0x3B80,0xFB41,0x3900,0xF9C1,0xF881,0x3840,
    0x2800,0xE8C1,0xE981,0x2940,0xEB01,0x2BC0,0x2A80,0xEA41,
    0xEE01,0x2EC0,0x2F80,0xEF41,0x2D00,0xEDC1,0xEC81,0x2C40,
    0xE401,0x24C0,0x2580,0xE541,0x2700,0xE7C1,0xE681,0x2640,
    0x2200,0xE2C1,0xE381,0x2340,0xE101,0x21C0,0x2080,0xE041,
    0xA001,0x60C0,0x6180,0xA141,0x6300,0xA3C1,0xA281,0x6240,
    0x6600,0xA6C1,0xA781,0x6740,0xA501,0x65C0,0x6480,0xA441,
    0x6C00,0xACC1,0xAD81,0x6D40,0xAF01,0x6FC0,0x6E80,0xAE41,
    0xAA01,0x6AC0,0x6B80,0xAB41,0x6900,0xA9C1,0xA881,0x6840,
    0x7800,0xB8C1,0xB981,0x7940,0xBB01,0x7BC0,0x7A80,0xBA41,
    0xBE01,0x7EC0,0x7F80,0xBF41,0x7D00,0xBDC1,0xBC81,0x7C40,
    0xB401,0x74C0,0x7580,0xB541,0x7700,0xB7C1,0xB681,0x7640,
    0x7200,0xB2C1,0xB381,0x7340,0xB101,0x71C0,0x7080,0xB041,
    0x5000,0x90C1,0x9181,0x5140,0x9301,0x53C0,0x5280,0x9241,
    0x9601,0x56C0,0x5780,0x9741,0x5500,0x95C1,0x9481,0x5440,
    0x9C01,0x5CC0,0x5D80,0x9D41,0x5F00,0x9FC1,0x9E81,0x5E40,
    0x5A00,0x9AC1,0x9B81,0x5B40,0x9901,0x59C0,0x5880,0x9841,
    0x8801,0x48C0,0x4980,0x8941,0x4B00,0x8BC1,0x8A81,0x4A40,
    0x4E00,0x8EC1,0x8F81,0x4F40,0x8D01,0x4DC0,0x4C80,0x8C41,
    0x4400,0x84C1,0x8581,0x4540,0x8701,0x47C0,0x4680,0x8641,
    0x8201,0x42C0,0x4380,0x8341,0x4100,0x81C1,0x8081,0x4040
};

uint16_t crc16_modbus(uint8_t* data, uint32_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint32_t i = 0; i < len; i++)
        crc = (crc >> 8) ^ crc16_table[(crc ^ data[i]) & 0xFF];
    return crc;
}

static uint8_t hex_char_to_nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

uint8_t* hex_to_bytes(const char* hex_str, uint32_t* out_len)
{
    uint32_t len = strlen(hex_str);
    *out_len = len / 2;
    static uint8_t result[2048];
    for (uint32_t i = 0; i < *out_len; i++)
        result[i] = (hex_char_to_nibble(hex_str[i*2]) << 4) |
                     hex_char_to_nibble(hex_str[i*2+1]);
    return result;
}

void bytes_to_hex(uint8_t* data, uint32_t len, char* hex_out)
{
    for (uint32_t i = 0; i < len; i++) {
        hex_out[i*2]   = "0123456789ABCDEF"[data[i] >> 4];
        hex_out[i*2+1] = "0123456789ABCDEF"[data[i] & 0x0F];
    }
    hex_out[len*2] = '\0';
}

int8_t parse_frame(uint8_t* buf, uint32_t len, uint16_t* dev_id,
                   uint8_t* frame_type, uint16_t* cmd_word,
                   uint8_t* content, uint8_t* content_len)
{
    if (len < 13) return -1;
    if (buf[0] != 0xA5 || buf[1] != 0xB6) return -2;
    if (buf[len-2] != 0xB6 || buf[len-1] != 0xA5) return -3;

    *dev_id = ((uint16_t)buf[2] << 8) | buf[3];
    *frame_type = buf[4];
    *cmd_word = ((uint16_t)buf[5] << 8) | buf[6];
    *content_len = buf[7];

    uint16_t recv_crc = ((uint16_t)buf[9 + *content_len] << 8) | buf[10 + *content_len];
    uint16_t calc_crc = crc16_modbus(buf, 9 + *content_len);

    if (recv_crc != calc_crc) return -4;

    if (*content_len > 0 && content != NULL)
        memcpy(content, &buf[9], *content_len);
    return 0;
}

void build_ack_frame(uint16_t dev_id, uint16_t cmd_word,
                     uint8_t* content, uint8_t content_len,
                     uint8_t* out_buf, uint32_t* out_len)
{
    uint32_t idx = 0;
    out_buf[idx++] = 0xA5;
    out_buf[idx++] = 0xB6;
    out_buf[idx++] = (dev_id >> 8) & 0xFF;
    out_buf[idx++] = dev_id & 0xFF;
    out_buf[idx++] = FRAME_TYPE_ACK;
    out_buf[idx++] = (cmd_word >> 8) & 0xFF;
    out_buf[idx++] = cmd_word & 0xFF;
    out_buf[idx++] = content_len;
    out_buf[idx++] = PROTOCOL_VERSION;
    if (content_len > 0 && content != NULL) {
        memcpy(&out_buf[idx], content, content_len);
        idx += content_len;
    }
    uint16_t crc = crc16_modbus(out_buf, idx);
    out_buf[idx++] = (crc >> 8) & 0xFF;
    out_buf[idx++] = crc & 0xFF;
    out_buf[idx++] = 0xB6;
    out_buf[idx++] = 0xA5;
    *out_len = idx;
}

uint32_t build_ack_ascii(uint16_t dev_id, uint16_t cmd_word,
                         uint8_t* content, uint8_t content_len,
                         char* out_str)
{
    uint8_t bin_buf[512];
    uint32_t bin_len;
    build_ack_frame(dev_id, cmd_word, content, content_len, bin_buf, &bin_len);
    bytes_to_hex(bin_buf, bin_len, out_str);
    return bin_len * 2;
}

void build_error_frame(uint16_t dev_id, uint8_t* out_buf, uint32_t* out_len)
{
    build_ack_frame(dev_id, ERR_CMD_WORD, NULL, 0, out_buf, out_len);
    out_buf[4] = FRAME_TYPE_ERR;
}

void send_binary_frame(uint8_t* bin_frame, uint32_t bin_len)
{
    char hex_buf[4096];
    bytes_to_hex(bin_frame, bin_len, hex_buf);
    rs485_send_buf((uint8_t*)hex_buf, bin_len * 2);
}

uint32_t baudrate_to_code(uint32_t baud)
{
    switch(baud) {
        case 4800:   return BAUD_4800;
        case 9600:   return BAUD_9600;
        case 19200:  return BAUD_19200;
        case 115200: return BAUD_115200;
        default:     return BAUD_19200;
    }
}

uint32_t code_to_baudrate(uint8_t code)
{
    switch(code) {
        case 11: return 4800;
        case 12: return 9600;
        case 13: return 19200;
        case 14: return 115200;
        default: return 19200;
    }
}
