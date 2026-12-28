// Blink, rung 1 of the ladder: using Puya's LL library.
//
// Board: PY32F030K28T6 dev board, three blue LEDs on PA2, PA3, PA4.
// The LEDs are ACTIVE LOW: pin low = on, pin high = off.

#include "py32f0xx.h"
#include "py32f0xx_ll_bus.h"
#include "py32f0xx_ll_gpio.h"
#include "py32f0xx_ll_utils.h"

int main(void)
{
    // Set up the 1 ms tick that LL_mDelay() counts. The chip starts at 8 MHz.
    LL_Init1msTick(8000000);

    // TODO 1: turn on the clock for port A.
    //         Look in vendor/ll/inc/py32f0xx_ll_bus.h for LL_IOP_GRP1_EnableClock.
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);

    // TODO 2: make PA2 an output.
    //         Look in vendor/ll/inc/py32f0xx_ll_gpio.h for LL_GPIO_SetPinMode.
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_OUTPUT);


    while (1) {
        // TODO 3: LED on, wait, LED off, wait.
        //         LL_GPIO_ResetOutputPin drives a pin low, LL_GPIO_SetOutputPin
        //         drives it high, and LL_mDelay(500) waits half a second.
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_2);
        LL_mDelay(100);
        LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_2);
        LL_mDelay(100);
    }
}
