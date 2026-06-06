/************************************************************
 * Copyright 2026 CIMC Copyright
 * File: bootloader.c - BootLoader main logic
 * Platform: 2026 CIMC IHD V0.4
 *
 * Flash Layout:
 *   0x08000000 - 0x0800FFFF : BootLoader (64K)
 *   0x08010000 - 0x08010FFF : Parameter area (4K)
 *   0x08011000 - 0x08030FFF : App area (128K)
 *
 * Firmware upgrade flow:
 *   1. App sends upgrade request -> device reboots to BootLoader
 *   2. BootLoader prints countdown, waits for "prepare firmware" command
 *   3. Receives .bin slices via ASCII hex transmission
 *   4. Verifies magic word (0x5AA5C33C in first 4 bytes)
 *   5. Erases App area, writes new firmware
 *   6. Jumps to App
************************************************************/
#include "bootloader.h"

static pFunction jump2app;
static uint8_t upgrade_active = 0;

/* Read parameter area to check if boot was from upgrade request */
static uint8_t check_upgrade_request(void)
{
    uint8_t flag = internal_flash_read_Char(PARAM_BOOT_FLAG_ADDR);
    return (flag == 0x5A) ? 1 : 0;
}

static void clear_upgrade_flag(void)
{
    internal_flash_erase(PARAM_BOOT_FLAG_ADDR & 0xFFFFF000);
    internal_flash_write_str_Char(PARAM_BOOT_FLAG_ADDR, (uint8_t*)"\x00", 1);
}

static void set_upgrade_flag(void)
{
    internal_flash_write_str_Char(PARAM_BOOT_FLAG_ADDR, (uint8_t*)"\x5A", 1);
}

void mcu_software_reset(void)
{
    __set_FAULTMASK(1);
    NVIC_SystemReset();
}

void iap_load_app(uint32_t appxaddr)
{
    if (((*(__IO uint32_t*)appxaddr) & 0x2FFE0000) == 0x20000000) {
        __disable_irq();
        SysTick->CTRL = 0;
        SysTick->LOAD = 0;
        SysTick->VAL = 0;
        for (uint32_t i = 0; i < 8; i++) {
            NVIC->ICER[i] = 0xFFFFFFFF;
            NVIC->ICPR[i] = 0xFFFFFFFF;
        }
        __DSB();
        __ISB();
        SCB->VTOR = appxaddr;
        __set_MSP(*(__IO uint32_t*)appxaddr);
        jump2app = (pFunction)(*(__IO uint32_t*)(appxaddr + 4));
        jump2app();
        while(1);
    }
}

void jump_to_app(void)
{
    uint32_t app_stack = *(volatile uint32_t*)APP_START_ADDR;
    uint32_t app_entry = *(volatile uint32_t*)(APP_START_ADDR + 4);
    if ((app_stack & 0x2FFE0000) == 0x20000000 &&
        (app_entry & 0xFF000000) == 0x08000000) {
        iap_load_app(APP_START_ADDR);
    }
    while(1);
}

static uint8_t verify_magic_and_prepare(void)
{
    /* Check magic word in received firmware */
    if (g_recv_bin_size < 4) return 0;
    uint32_t magic = (g_recv_bin_data[0] << 24) | (g_recv_bin_data[1] << 16) |
                     (g_recv_bin_data[2] << 8)  | g_recv_bin_data[3];
    return (magic == MAGIC_WORD) ? 1 : 0;
}

static void erase_app_area(void)
{
    /* Erase 32 pages (128KB = 4KB * 32) from APP_START_ADDR */
    uint32_t addr = APP_START_ADDR;
    while (addr < APP_START_ADDR + 128 * 1024) {
        internal_flash_erase(addr);
        addr += 4 * 1024;
    }
}

static void write_firmware(void)
{
    internal_flash_write_str_Char(APP_START_ADDR, g_recv_bin_data, g_recv_bin_size);
}

static void process_upgrade_flow(void)
{
    uint8_t bin_buf[4096];
    uint32_t bin_len = 0;
    uint32_t countdown_start = 0;
    uint8_t countdown = 10;
    uint8_t wait_firmware = 0;

    /* Print upgrade prompt */
    printf("using command to interrupt start Application\r\n");

    countdown_start = 0;
    while (countdown > 0) {
        rs485_recv_buf();

        if (recv_flag) {
            recv_flag = 0;
            uint16_t dev_id, cmd_word;
            uint8_t frame_type, content_len;
            uint8_t content[256];
            int8_t ret = parse_frame(recv_real_buf, recv_real_len,
                                     &dev_id, &frame_type, &cmd_word,
                                     content, &content_len);
            if (ret == 0 && frame_type == FRAME_TYPE_CMD &&
                cmd_word == CMD_UPGRADE_PREPARE) {
                /* Send OK */
                uint8_t ack_buf[512];
                uint32_t ack_len;
                content[0] = 0xFF;
                build_ack_frame(dev_id, cmd_word, content, 1, ack_buf, &ack_len);
                send_ascii_frame(ack_buf, ack_len);
                wait_firmware = 1;
                break;
            }
        }

        printf("wait for start Application (%ds)...\r\n", countdown);
        delay_1ms(1000);
        countdown--;
    }

    /* If prepare command received, wait for firmware slices */
    if (wait_firmware) {
        delay_1ms(500);
        bin_len = 0;
        memset(g_recv_bin_data, 0, sizeof(g_recv_bin_data));

        /* Receive bin slices (each 256 bytes, between slices ~5ms) */
        uint32_t total_timeout = 30000;
        uint32_t elapsed = 0;
        while (elapsed < total_timeout) {
            delay_1ms(10);
            elapsed += 10;

            rs485_recv_buf();
            if (recv_flag) {
                recv_flag = 0;
                if (bin_len + recv_real_len < sizeof(g_recv_bin_data)) {
                    memcpy(&g_recv_bin_data[bin_len], recv_real_buf, recv_real_len);
                    bin_len += recv_real_len;
                    elapsed = 0;
                }
            }
            if (bin_len > 0 && elapsed > 200) break;
        }
        g_recv_bin_size = bin_len;

        /* Verify magic word */
        if (verify_magic_and_prepare()) {
            uint8_t tmp_buf[512];
            uint32_t tmp_len;
            uint8_t c[1] = {0xFF};
            build_ack_frame(DEFAULT_DEV_ID, CMD_UPGRADE_PREPARE, c, 1, tmp_buf, &tmp_len);
            send_ascii_frame(tmp_buf, tmp_len);
            delay_1ms(200);

            /* Wait for execute command */
            uint32_t exec_timeout = 0;
            uint8_t exec_ok = 0;
            while (exec_timeout < 10000) {
                delay_1ms(10);
                exec_timeout += 10;
                rs485_recv_buf();
                if (recv_flag) {
                    recv_flag = 0;
                    uint16_t did, cw;
                    uint8_t ft, cl;
                    uint8_t cc[256];
                    if (parse_frame(recv_real_buf, recv_real_len,
                                   &did, &ft, &cw, cc, &cl) == 0 &&
                        ft == FRAME_TYPE_CMD && cw == CMD_UPGRADE_EXEC) {
                        build_ack_frame(did, cw, c, 1, tmp_buf, &tmp_len);
                        send_ascii_frame(tmp_buf, tmp_len);
                        exec_ok = 1;
                        break;
                    }
                }
            }

            if (exec_ok) {
                erase_app_area();
                write_firmware();
                clear_upgrade_flag();
                delay_1ms(500);
                mcu_software_reset();
            }
        } else {
            /* Magic verification failed, send error */
            uint8_t err_buf[512];
            uint32_t err_len;
            build_error_frame(DEFAULT_DEV_ID, err_buf, &err_len);
            send_ascii_frame(err_buf, err_len);
        }
    }

    /* Timeout: jump to App */
    jump_to_app();
}

static void normal_flow(void)
{
    delay_1ms(5000);
    jump_to_app();
}

void bootloader_main(void)
{
    LED_Init();
    LED_Off(LED1_PORT, LED1_PIN);
    LED_Off(LED2_PORT, LED2_PIN);

    rs485_init(19200);

    if (check_upgrade_request()) {
        process_upgrade_flow();
    } else {
        normal_flow();
    }

    while(1) {
        delay_1ms(1000);
    }
}
