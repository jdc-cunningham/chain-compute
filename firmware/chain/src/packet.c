#include "main.h"
#include "packet.h"

void packet_send(uint8_t start, const packet_t *p)
{
    uint8_t body[10] = { p->number, p->job,
        p->a, p->a >> 8, p->a >> 16, p->a >> 24, // lowest byte first
        p->b, p->b >> 8, p->b >> 16, p->b >> 24 };
    uint8_t sum = 0;
    uart_send(start);
    for (unsigned i = 0; i < sizeof body; i++) { uart_send(body[i]); sum += body[i]; }
    uart_send(~sum);
}

static uint32_t number32(const uint8_t *b)
{
    return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24;
}

int packet_receive(uint8_t start, packet_t *p)
{
    static uint8_t body[11], count, inside; // inside: the start byte has been seen
    static uint32_t last;
    uint8_t byte;

    // The bytes of one message arrive back to back. After a gap, the rest isn't coming.
    if (inside && millis() - last > 20) inside = 0;

    while (uart_receive(&byte)) {
        last = millis();
        if (!inside) { inside = byte == start; count = 0; continue; }
        body[count++] = byte;
        if (count < sizeof body) continue;
        inside = 0;
        uint8_t sum = 0;
        for (int i = 0; i < 10; i++) sum += body[i];
        if ((uint8_t)~sum != body[10]) continue; // damaged: ignore it, the master will ask again
        p->number = body[0];
        p->job    = body[1];
        p->a      = number32(body + 2);
        p->b      = number32(body + 6);
        return 1;
    }
    return 0;
}
