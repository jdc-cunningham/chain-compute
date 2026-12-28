#include "main.h"

core_t core;

static uint32_t candidate = 3;
static uint32_t idle_cycles, window_start;

void core_set_working(uint8_t on)
{
    if (on && !core.working) { core.primes = 0; candidate = 3; } // start over
    core.working = on;
}

// The job: test one number. The chip has no divide instruction, so every % is slow software.
static void find_primes(void)
{
    uint32_t n = candidate, d = 3;
    while (d * d <= n && n % d) d += 2;
    if (d * d > n) core.primes++;
    candidate = n < 60000 ? n + 2 : 3;
    if (candidate == 3) core.primes = 0;
}

// Sleep until the next interrupt (at most 1 ms away) and time it with the SysTick counter,
// which counts DOWN once per clock cycle. Interrupts still wake the chip while they are
// disabled, but their handlers wait until __enable_irq(), so they don't count as idle.
static void sleep(void)
{
    __disable_irq();
    uint32_t before = SysTick->VAL;
    __WFI();
    uint32_t after = SysTick->VAL;
    __enable_irq();
    idle_cycles += before >= after ? before - after : before + SysTick->LOAD + 1 - after;
}

int core_step(void)
{
    if (core.working) find_primes(); else sleep();

    uint32_t elapsed = millis() - window_start;
    if (elapsed < 250) return 0;
    uint32_t idle = idle_cycles / (elapsed * (SystemCoreClock / 1000 / 100)); // percent
    core.load = idle >= 100 ? 0 : 100 - idle;
    idle_cycles = 0;
    window_start += elapsed;
    return 1;
}
