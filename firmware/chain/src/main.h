// Shared by both programs. The display driver includes this file too.
#pragma once
#include <stdint.h>
#include "py32f0xx.h"
#include "py32f0xx_ll_bus.h"
#include "py32f0xx_ll_cortex.h"
#include "py32f0xx_ll_gpio.h"
#include "py32f0xx_ll_i2c.h"
#include "py32f0xx_ll_rcc.h"
#include "py32f0xx_ll_usart.h"
#include "py32f0xx_ll_utils.h"

// Which pins to use. The Makefile defines BARE_CHIP for the targets ending in -bare.
// ALT_SCREEN is for a bare master whose legs 18 and 19 leak to the grounded leg 20 beside them:
// the screen moves to legs 11 and 12, and the link to legs 5 and 6.
#ifdef ALT_SCREEN
#define OLED_PORT GPIOA
#define OLED_SCL LL_GPIO_PIN_9  // leg 11
#define OLED_SDA LL_GPIO_PIN_10 // leg 12
#else
#define OLED_PORT GPIOB
#define OLED_SCL LL_GPIO_PIN_6  // leg 18
#define OLED_SDA LL_GPIO_PIN_7  // leg 19
#endif

#ifdef BARE_CHIP // hand-soldered PY32F030F18P6 (TSSOP-20)
#ifdef ALT_SCREEN
#define LINK_TX LL_GPIO_PIN_2  // leg 5
#define LINK_RX LL_GPIO_PIN_3  // leg 6
#else
#define LINK_TX LL_GPIO_PIN_9  // leg 11
#define LINK_RX LL_GPIO_PIN_10 // leg 12
#endif
#define LED_PIN LL_GPIO_PIN_11 // leg 13
#define CLICK_PIN LL_GPIO_PIN_4 // leg 16, port B (master only)
#define MOVE_PIN  LL_GPIO_PIN_5 // leg 17, port B (master only)
#else            // dev board
#define LINK_TX LL_GPIO_PIN_2
#define LINK_RX LL_GPIO_PIN_3
#define LED_PIN LL_GPIO_PIN_4
#define CLICK_PIN LL_GPIO_PIN_1 // port B
#define MOVE_PIN  LL_GPIO_PIN_0 // port B
#endif

// board.c: 24 MHz clock, 1 ms tick, and the LED (off)
void board_init(void);
uint32_t millis(void);             // ms since power-on
void on_tick(void);                // define this to run code every ms, in the tick interrupt
void led_on(void);
void led_off(void);

// uart.c: TX = LINK_TX, RX = LINK_RX, both on port A. Wires cross: my TX goes to the other board's RX.
void uart_init(uint32_t baud);
void uart_send(uint8_t byte);      // waits until there is room, then sends
int  uart_receive(uint8_t *byte);  // 1 = got a byte, 0 = nothing has arrived. Never waits.

// core.c: the job each chip can run, and how busy the chip is
typedef struct {
    uint8_t  load;     // percent of the last 250 ms spent awake
    uint8_t  working;  // 1 = finding primes
    uint16_t primes;   // found so far
} core_t;
extern core_t core;
void core_set_working(uint8_t on);
int  core_step(void);  // call from the main loop: works or sleeps. Returns 1 every 250 ms.

// link.c: what the boards say to each other
void link_send_status(const core_t *c);     // node -> head
int  link_receive_status(core_t *c);        // 1 = a complete, valid status arrived
void link_send_command(uint8_t working);    // head -> node
int  link_receive_command(uint8_t *working);

// oled_i2c.c: SCL = OLED_SCL, SDA = OLED_SDA. The LED turns on if the display stops answering.
void oled_i2c_init(void);          // call again to retry after a failure
int  oled_i2c_ok(void);            // 0 = the display stopped answering
void APP_I2C_Transmit(uint8_t devAddress, uint8_t memAddress, uint8_t *pData, uint16_t len);
