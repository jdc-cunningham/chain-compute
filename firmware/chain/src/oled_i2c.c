// Sends data to the OLED. The pins are chosen in main.h.
#include "main.h"

static uint8_t i2c_failed;

void oled_i2c_init(void)
{
    i2c_failed = 0;
    led_off();
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);

    // A display that was interrupted mid-byte can hold SDA low while it waits for more clocks.
    // Give it nine by hand so it finishes and lets go.
    LL_GPIO_SetOutputPin(OLED_PORT, OLED_SCL);
    LL_GPIO_SetPinOutputType(OLED_PORT, OLED_SCL, LL_GPIO_OUTPUT_OPENDRAIN);
    LL_GPIO_SetPinPull(OLED_PORT, OLED_SCL, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(OLED_PORT, OLED_SCL, LL_GPIO_MODE_OUTPUT);
    for (int i = 0; i < 9; i++) {
        LL_GPIO_ResetOutputPin(OLED_PORT, OLED_SCL);
        LL_mDelay(1);
        LL_GPIO_SetOutputPin(OLED_PORT, OLED_SCL);
        LL_mDelay(1);
    }

    // Hand both pins to the I2C hardware (alternate function 6).
    // Open drain: the chip only ever pulls the wires low; pull-up resistors make them high.
    LL_GPIO_InitTypeDef pins = {
        .Pin = OLED_SCL | OLED_SDA,
        .Mode = LL_GPIO_MODE_ALTERNATE,
        .Speed = LL_GPIO_SPEED_FREQ_HIGH,
        .OutputType = LL_GPIO_OUTPUT_OPENDRAIN,
        .Pull = LL_GPIO_PULL_UP,
        .Alternate = LL_GPIO_AF_6,
    };
    LL_GPIO_Init(OLED_PORT, &pins);

    LL_APB1_GRP1_ForceReset(LL_APB1_GRP1_PERIPH_I2C1);
    LL_APB1_GRP1_ReleaseReset(LL_APB1_GRP1_PERIPH_I2C1);

    LL_I2C_InitTypeDef i2c = {
        .ClockSpeed = LL_I2C_MAX_SPEED_FAST, // 400 kHz
        .DutyCycle = LL_I2C_DUTYCYCLE_2,
        .OwnAddress1 = 0,
        .TypeAcknowledge = LL_I2C_NACK,
    };
    LL_I2C_Init(I2C1, &i2c);
}

int oled_i2c_ok(void) { return !i2c_failed; }

// Wait until a status flag is set. Gives up after a few ms so a loose wire can't hang us.
static int wait_flag(uint32_t flag)
{
    for (uint32_t i = 0; i < 20000; i++) {
        uint32_t sr1 = I2C1->SR1;
        if (sr1 & I2C_SR1_AF) return 0; // nobody acknowledged
        if (sr1 & flag) return 1;
    }
    return 0;
}

static int send(uint8_t address, uint8_t control, const uint8_t *data, uint16_t len)
{
    LL_I2C_GenerateStartCondition(I2C1);
    if (!wait_flag(I2C_SR1_SB)) return 0;

    LL_I2C_TransmitData8(I2C1, address & 0xFE); // lowest bit 0 = write
    if (!wait_flag(I2C_SR1_ADDR)) return 0;
    LL_I2C_ClearFlag_ADDR(I2C1);

    LL_I2C_TransmitData8(I2C1, control); // 0x00 = commands follow, 0x40 = pixels follow
    while (len--) {
        if (!wait_flag(I2C_SR1_TXE)) return 0;
        LL_I2C_TransmitData8(I2C1, *data++);
    }
    return wait_flag(I2C_SR1_BTF); // last byte fully sent
}

void APP_I2C_Transmit(uint8_t devAddress, uint8_t memAddress, uint8_t *pData, uint16_t len)
{
    if (i2c_failed) return;
    int ok = send(devAddress, memAddress, pData, len);
    LL_I2C_GenerateStopCondition(I2C1);
    for (uint32_t i = 0; i < 20000 && LL_I2C_IsActiveFlag_BUSY(I2C1); i++) {}
    if (!ok) {
        i2c_failed = 1;
        led_on(); // error light on
    }
}
