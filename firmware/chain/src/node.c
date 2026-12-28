// Board 2: counts up and sends each number to board 1.
#include "main.h"

int main(void)
{
    board_init();
    uart_init(115200);

    uint8_t count = 0;

    while (1) {
        // TODO 1: send count to the other board, using uart_send().

        // TODO 2: add 1 to count, then wait 500 ms.
        //         A uint8_t holds 0 to 255. What happens after 255?
    }
}
