/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: usart.h - RS485 UART Driver for APP
 * Platform: 2026 CIMC IHD V0.4
 * USART0: PA9(TX), PA10(RX), RS485 direction: PC0
 * Default: 19200-8-N-1
************************************************************/
#ifndef __USART_H
#define __USART_H
#include "HeaderFiles.h"

#define USART_PORT       GPIOA
#define USART0_DEV       USART0
#define USART_TX_Pin     GPIO_PIN_9
#define USART_RX_Pin     GPIO_PIN_10
#define USART_RCU        RCU_USART0
#define USART_PIN_RCU    RCU_GPIOA

#define RS485_DIR_PORT   GPIOC
#define RS485_DIR_PIN    GPIO_PIN_0
#define RS485_DIR_RCU    RCU_GPIOC

#define USART_RECV_BUF_SIZE 2048

extern uint8_t recv_buf[USART_RECV_BUF_SIZE];
extern uint8_t recv_real_buf[USART_RECV_BUF_SIZE];
extern uint32_t recv_len;
extern uint32_t recv_real_len;
extern uint8_t recv_flag;

void rs485_init(uint32_t baudrate);
void rs485_deinit(void);
void rs485_reinit(uint32_t baudrate);
void rs485_send_byte(uint8_t data);
void rs485_send_buf(uint8_t* data, uint32_t len);
void rs485_send_str(const char* str);
void rs485_recv_buf(void);
int fputc(int ch, FILE* f);
uint32_t rs485_get_baudrate(void);

#endif
