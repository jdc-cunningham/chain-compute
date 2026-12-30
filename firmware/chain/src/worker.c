// The generic node. It waits for a request, does the job, sends the result.
// Every worker runs this same program: the master knows which wire each one is on.
#include "main.h"
#include "packet.h"

int main(void)
{
    board_init();
    uart_init(115200);

    while (1) {
        packet_t p;
        if (packet_receive(REQUEST, &p)) {
            led_on();
            p.a = job_run(&p);
            p.b = core.load;
            packet_send(REPLY, &p);
            led_off();
        }
        core_step(); // sleeps until something happens, and keeps core.load up to date
    }
}
