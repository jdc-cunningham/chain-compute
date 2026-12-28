#include "main.h"

static volatile uint32_t ms;
__WEAK void on_tick(void) {} // a program can define its own version
void SysTick_Handler(void) { ms++; on_tick(); }
uint32_t millis(void) { return ms; }

void board_init(void)
{
    // Run the internal oscillator at 24 MHz instead of the default 8 MHz.
    LL_RCC_HSI_Enable();
    LL_RCC_HSI_SetCalibFreq(LL_RCC_HSICALIBRATION_24MHz);
    while (!LL_RCC_HSI_IsReady()) {}
    LL_Init1msTick(24000000);
    LL_SYSTICK_EnableIT(); // also run SysTick_Handler every ms
    LL_SetSystemCoreClock(24000000);

    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOB);
    led_off();
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_OUTPUT);
}

// The LED is active low.
void led_on(void)  { LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4); }
void led_off(void) { LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4); }
