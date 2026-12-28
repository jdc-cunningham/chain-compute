// Shared by both programs. The display driver includes this file too.
#pragma once
#include <stdint.h>
#include "py32f0xx.h"
#include "py32f0xx_ll_bus.h"
#include "py32f0xx_ll_gpio.h"
#include "py32f0xx_ll_i2c.h"
#include "py32f0xx_ll_rcc.h"
#include "py32f0xx_ll_usart.h"
#include "py32f0xx_ll_utils.h"

// board.c: 24 MHz clock, LL_mDelay(), and the PA4 LED (off)
void board_init(void);
void led_on(void);
void led_off(void);

// uart.c: TX = PA2, RX = PA3. Wires cross: my TX goes to the other board's RX.
void uart_init(uint32_t baud);
void uart_send(uint8_t byte);      // waits until there is room, then sends
int  uart_receive(uint8_t *byte);  // 1 = got a byte, 0 = nothing has arrived. Never waits.

// oled_i2c.c (head only): SCL = PB6, SDA = PB7. PA4 LED turns on if the display stops answering.
void oled_i2c_init(void);
void APP_I2C_Transmit(uint8_t devAddress, uint8_t memAddress, uint8_t *pData, uint16_t len);
