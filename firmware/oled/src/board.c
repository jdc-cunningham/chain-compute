// Board setup and I2C sending. SCL = PB6, SDA = PB7.
#include "main.h"

volatile uint8_t i2c_failed;

void board_init(void)
{
    // Run the internal oscillator at 24 MHz instead of the default 8 MHz.
    LL_RCC_HSI_Enable();
    LL_RCC_HSI_SetCalibFreq(LL_RCC_HSICALIBRATION_24MHz);
    while (!LL_RCC_HSI_IsReady()) {}
    LL_Init1msTick(24000000);
    LL_SetSystemCoreClock(24000000);

    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOB);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);

    // PA2 LED is the error light. It is active low, so high = off.
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_2);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_OUTPUT);

    // Hand PB6 and PB7 to the I2C hardware (alternate function 6).
    // Open drain: the chip only ever pulls the wires low; pull-up resistors make them high.
    LL_GPIO_InitTypeDef pins = {
        .Pin = LL_GPIO_PIN_6 | LL_GPIO_PIN_7,
        .Mode = LL_GPIO_MODE_ALTERNATE,
        .Speed = LL_GPIO_SPEED_FREQ_HIGH,
        .OutputType = LL_GPIO_OUTPUT_OPENDRAIN,
        .Pull = LL_GPIO_PULL_UP,
        .Alternate = LL_GPIO_AF_6,
    };
    LL_GPIO_Init(GPIOB, &pins);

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
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_2); // error light on
    }
}
