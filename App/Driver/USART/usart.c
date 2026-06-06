/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: usart.c - RS485 UART Driver for APP
 * USART0: PA9(TX), PA10(RX), RS485 direction: PC0
 * Default baudrate: 19200, 8 data bits, 1 stop bit, no parity
************************************************************/
#include "usart.h"

uint8_t recv_buf[USART_RECV_BUF_SIZE] = {0};
uint8_t recv_real_buf[USART_RECV_BUF_SIZE] = {0};
uint32_t recv_len = 0;
uint32_t recv_real_len = 0;
uint8_t recv_flag = 0;

static uint32_t current_baudrate = 19200;

void rs485_init(uint32_t baudrate)
{
    current_baudrate = baudrate;

    nvic_irq_enable(USART0_IRQn, 3, 2);

    rcu_periph_clock_enable(USART_RCU);
    rcu_periph_clock_enable(USART_PIN_RCU);
    rcu_periph_clock_enable(RS485_DIR_RCU);

    /* RS485 direction pin - low=RX, high=TX */
    gpio_mode_set(RS485_DIR_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, RS485_DIR_PIN);
    gpio_output_options_set(RS485_DIR_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RS485_DIR_PIN);
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);

    /* TX */
    gpio_af_set(USART_PORT, GPIO_AF_7, USART_TX_Pin);
    gpio_mode_set(USART_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, USART_TX_Pin);
    gpio_output_options_set(USART_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART_TX_Pin);

    /* RX */
    gpio_af_set(USART_PORT, GPIO_AF_7, USART_RX_Pin);
    gpio_mode_set(USART_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, USART_RX_Pin);
    gpio_output_options_set(USART_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART_RX_Pin);

    usart_deinit(USART0_DEV);
    usart_baudrate_set(USART0_DEV, baudrate);
    usart_word_length_set(USART0_DEV, USART_WL_8BIT);
    usart_stop_bit_set(USART0_DEV, USART_STB_1BIT);
    usart_parity_config(USART0_DEV, USART_PM_NONE);
    usart_receive_config(USART0_DEV, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0_DEV, USART_TRANSMIT_ENABLE);
    usart_enable(USART0_DEV);

    usart_interrupt_enable(USART0_DEV, USART_INT_RBNE);
    usart_interrupt_enable(USART0_DEV, USART_INT_IDLE);
}

void rs485_deinit(void)
{
    usart_disable(USART0_DEV);
    usart_deinit(USART0_DEV);
    nvic_irq_disable(USART0_IRQn);
}

void rs485_reinit(uint32_t baudrate)
{
    rs485_deinit();
    nvic_irq_enable(USART0_IRQn, 3, 2);
    current_baudrate = baudrate;

    rcu_periph_clock_enable(USART_RCU);
    rcu_periph_clock_enable(USART_PIN_RCU);
    rcu_periph_clock_enable(RS485_DIR_RCU);

    gpio_af_set(USART_PORT, GPIO_AF_7, USART_TX_Pin);
    gpio_mode_set(USART_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, USART_TX_Pin);
    gpio_output_options_set(USART_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART_TX_Pin);
    gpio_af_set(USART_PORT, GPIO_AF_7, USART_RX_Pin);
    gpio_mode_set(USART_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, USART_RX_Pin);
    gpio_output_options_set(USART_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART_RX_Pin);

    usart_baudrate_set(USART0_DEV, baudrate);
    usart_word_length_set(USART0_DEV, USART_WL_8BIT);
    usart_stop_bit_set(USART0_DEV, USART_STB_1BIT);
    usart_parity_config(USART0_DEV, USART_PM_NONE);
    usart_receive_config(USART0_DEV, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0_DEV, USART_TRANSMIT_ENABLE);
    usart_enable(USART0_DEV);

    usart_interrupt_enable(USART0_DEV, USART_INT_RBNE);
    usart_interrupt_enable(USART0_DEV, USART_INT_IDLE);
}

void rs485_send_byte(uint8_t data)
{
    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    usart_data_transmit(USART0_DEV, data);
    while(RESET == usart_flag_get(USART0_DEV, USART_FLAG_TBE));
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);
}

void rs485_send_buf(uint8_t* data, uint32_t len)
{
    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    for (uint32_t i = 0; i < len; i++) {
        usart_data_transmit(USART0_DEV, data[i]);
        while(RESET == usart_flag_get(USART0_DEV, USART_FLAG_TBE));
    }
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);
}

void rs485_send_str(const char* str)
{
    uint32_t len = strlen(str);
    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    for (uint32_t i = 0; i < len; i++) {
        usart_data_transmit(USART0_DEV, str[i]);
        while(RESET == usart_flag_get(USART0_DEV, USART_FLAG_TBE));
    }
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);
}

void rs485_recv_buf(void)
{
    if (recv_flag) recv_flag = 0;
}

uint32_t rs485_get_baudrate(void) { return current_baudrate; }

int fputc(int ch, FILE* f)
{
    rs485_send_byte((uint8_t)ch);
    return ch;
}

void USART0_IRQHandler(void)
{
    if (usart_interrupt_flag_get(USART0_DEV, USART_INT_FLAG_RBNE) != RESET) {
        if (recv_len < USART_RECV_BUF_SIZE)
            recv_buf[recv_len++] = usart_data_receive(USART0_DEV);
        else
            usart_data_receive(USART0_DEV);
    }
    if (usart_interrupt_flag_get(USART0_DEV, USART_INT_FLAG_IDLE) != RESET && recv_len != 0) {
        usart_data_receive(USART0_DEV);
        memcpy(recv_real_buf, recv_buf, recv_len);
        recv_real_len = recv_len;
        recv_len = 0;
        recv_flag = 1;
    }
}
