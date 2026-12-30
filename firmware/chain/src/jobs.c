// To add a job: give it a number in packet.h, write a function here, add a case below.
#include "packet.h"

static int is_prime(uint32_t n)
{
    if (n < 4) return n >= 2;
    if (n % 2 == 0) return 0;
    for (uint32_t d = 3; d <= n / d; d += 2)
        if (n % d == 0) return 0;
    return 1;
}

static uint32_t count_primes(uint32_t from, uint32_t to)
{
    uint32_t count = 0;
    for (uint32_t n = from; n < to; n++) count += is_prime(n);
    return count;
}

uint32_t job_run(packet_t *p)
{
    switch (p->job) {
    case JOB_HELLO:  return 1;
    case JOB_PRIMES: return count_primes(p->a, p->b);
    default:         p->job = JOB_UNKNOWN; return 0;
    }
}
