// Board 2: does what the head tells it, and reports how busy it is 4 times a second.
#include "main.h"

int main(void)
{
    board_init();
    uart_init(115200);

    while (1) {
        uint8_t on;
        if (link_receive_command(&on)) {
            core_set_working(on);
            if (on) led_on(); else led_off();
        }
        if (core_step()) link_send_status(&core);
    }
}
