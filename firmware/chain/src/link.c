// Status:  A5 load working primes_low primes_high checksum
// Command: C0 = stop, C1 = start
#include "main.h"

void link_send_status(const core_t *c)
{
    uint8_t p[] = { c->load, c->working, c->primes & 0xFF, c->primes >> 8 };
    uint8_t sum = 0;
    uart_send(0xA5);
    for (unsigned i = 0; i < sizeof p; i++) { uart_send(p[i]); sum += p[i]; }
    uart_send(~sum);
}

int link_receive_status(core_t *c)
{
    static uint8_t p[5], count; // count: 0 = waiting for A5
    uint8_t byte;
    while (uart_receive(&byte)) {
        if (count == 0) { count = byte == 0xA5; continue; }
        p[count++ - 1] = byte;
        if (count < 6) continue;
        count = 0;
        if ((uint8_t)~(p[0] + p[1] + p[2] + p[3]) != p[4]) continue; // damaged: ignore it
        c->load = p[0];
        c->working = p[1];
        c->primes = p[2] | p[3] << 8;
        return 1;
    }
    return 0;
}

void link_send_command(uint8_t working) { uart_send(0xC0 | (working & 1)); }

int link_receive_command(uint8_t *working)
{
    uint8_t byte;
    if (!uart_receive(&byte) || (byte & 0xFE) != 0xC0) return 0;
    *working = byte & 1;
    return 1;
}
