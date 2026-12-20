#ifndef ORZO_HW_H
#define ORZO_HW_H
#include "stm32h7xx_hal.h"
#include <stdbool.h>
#include <stdint.h>
void hw_init(void);
uint32_t hw_millis(void);
void hw_delay_ms(uint32_t ms);
void hw_leds(bool green, bool yellow, bool red);
bool hw_user_button(void);
void hw_uart_text(const char *text);
void hw_uart_hex(uint8_t byte);
uint8_t hw_spi_byte(uint8_t x);
void hw_rfid_cs(bool selected);
bool hw_i2c_write(uint8_t addr, uint8_t reg, uint8_t data);
bool hw_i2c_read(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t len);
void hw_keypad_row(uint8_t row);
bool hw_keypad_col(uint8_t col);
#endif
