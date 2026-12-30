// The master: asks a worker to do jobs and shows the answers.
// Says hello 4 times a second. Click (CLICK_PIN in main.h) sends a real job: count the primes below 60000.
#include <stdio.h>
#include "main.h"
#include "packet.h"
#include "ssd1306.h"

#define LIMIT 60000

static uint8_t click_level, click_down;
static volatile uint8_t clicked;

void on_tick(void) // every ms: debounce the button, as in head.c
{
    int low = !LL_GPIO_IsInputPinSet(GPIOB, CLICK_PIN);
    if (low) { if (click_level < 10) click_level++; }
    else     { if (click_level > 0)  click_level--; }
    if (click_level == 10 && !click_down) { click_down = 1; clicked = 1; }
    if (click_level == 0) click_down = 0;
}

static packet_t request;
static uint8_t  waiting;        // a request is out and not answered yet
static uint32_t sent_at;
static uint8_t  linked;
static uint32_t primes, took;   // the last finished prime job
static uint8_t  have_primes;

static void ask(uint8_t job, uint32_t a, uint32_t b)
{
    request = (packet_t){ .number = request.number + 1, .job = job, .a = a, .b = b };
    packet_send(REQUEST, &request);
    sent_at = millis();
    waiting = 1;
}

static void text(int y, char *s)
{
    SSD1306_GotoXY(0, y);
    SSD1306_Puts(s, &Font_6x10, 1);
}

static void draw(void)
{
    char s[24];
    SSD1306_Fill(0);
    text(0, "MASTER");
    text(16, linked ? "worker: ready" : "worker: no link");
    if (waiting && request.job == JOB_PRIMES) {
        text(16, "worker: working...");
    } else if (have_primes) {
        snprintf(s, sizeof s, "%lu primes", (unsigned long)primes);
        text(32, s);
        snprintf(s, sizeof s, "in %lu ms", (unsigned long)took);
        text(44, s);
    } else if (linked) {
        text(32, "Click: count primes");
    }
    SSD1306_UpdateScreen();
}

int main(void)
{
    board_init();
    LL_GPIO_SetPinPull(GPIOB, CLICK_PIN, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOB, CLICK_PIN, LL_GPIO_MODE_INPUT);
    oled_i2c_init();
    uart_init(115200);
    SSD1306_Init();

    while (1) {
        packet_t reply;
        // Only the answer to the latest request counts. A late one has an old number.
        if (packet_receive(REPLY, &reply) && waiting && reply.number == request.number) {
            waiting = 0;
            linked = 1;
            if (reply.job == JOB_PRIMES) {
                primes = reply.a;
                took = millis() - sent_at;
                have_primes = 1;
            }
        }

        // No answer: a hello should come back at once, a real job can take a while.
        if (waiting && millis() - sent_at > (request.job == JOB_HELLO ? 200 : 20000)) {
            waiting = 0;
            linked = 0;
        }

        if (clicked && !waiting) {
            clicked = 0;
            if (linked) { ask(JOB_PRIMES, 0, LIMIT); draw(); }
        }

        if (core_step()) { // 4 times a second
            if (!waiting) ask(JOB_HELLO, 0, 0);
            draw();
        }
    }
}
