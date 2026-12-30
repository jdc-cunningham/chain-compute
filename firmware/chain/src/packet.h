// What the master and the workers say to each other. Every message is 12 bytes:
//   start  number  job  a (4 bytes)  b (4 bytes)  checksum
// Request (master -> worker): a and b are the job's inputs.
// Reply   (worker -> master): a is the result, b is the worker's load in percent.
// The worker copies number and job into its reply, so the master knows what was answered.
#pragma once
#include <stdint.h>

#define REQUEST 0x5A // start bytes. They differ so a chip can't mistake its own message
#define REPLY   0xA5 // for one from the other side.

typedef struct {
    uint8_t  number;
    uint8_t  job;
    uint32_t a, b;
} packet_t;

void packet_send(uint8_t start, const packet_t *p);
int  packet_receive(uint8_t start, packet_t *p); // 1 = a complete, valid one arrived. Never waits.

// jobs.c: the list of things a worker can do
#define JOB_HELLO   0    // result: 1
#define JOB_PRIMES  1    // result: how many primes n there are with a <= n < b
#define JOB_UNKNOWN 0xFF // in a reply: this worker doesn't have that job
uint32_t job_run(packet_t *p);
