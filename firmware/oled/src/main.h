// Shared declarations. The display driver in lib/ includes this file too.
#pragma once
#include <stdint.h>
#include "py32f0xx.h"
#include "py32f0xx_ll_bus.h"
#include "py32f0xx_ll_gpio.h"
#include "py32f0xx_ll_i2c.h"
#include "py32f0xx_ll_rcc.h"
#include "py32f0xx_ll_system.h"
#include "py32f0xx_ll_utils.h"

// Clock, LED pin and I2C setup. Call once, first thing in main().
void board_init(void);

// Set to 1 if the display ever stops answering. The PA2 LED turns on too.
extern volatile uint8_t i2c_failed;

// Used by the display driver: send a control byte, then len data bytes.
void APP_I2C_Transmit(uint8_t devAddress, uint8_t memAddress, uint8_t *pData, uint16_t len);
