// The master: asks a worker to do jobs and shows the answers.
// Says hello 4 times a second and counts button presses. Click (CLICK_PIN in main.h) sends a real job: count the primes below 60000.
#include <stdio.h>
#include "main.h"
#include "packet.h"
#include "ssd1306.h"

#define LIMIT 60000

// Checked every ms by the tick interrupt, so presses aren't missed while drawing (see head.c).
typedef struct {
    uint32_t pin;
    uint8_t  level, down;
    volatile uint32_t count; // presses since power-on
} button_t;
static button_t click = { .pin = CLICK_PIN }, move = { .pin = MOVE_PIN };

static void button_tick(button_t *b)
{
    int low = !LL_GPIO_IsInputPinSet(GPIOB, b->pin); // active low
    if (low) { if (b->level < 10) b->level++; }
    else     { if (b->level > 0)  b->level--; }
    if (b->level == 10 && !b->down) { b->down = 1; b->count++; }
    if (b->level == 0) b->down = 0;
}

void on_tick(void)
{
    button_tick(&click);
    button_tick(&move);
}

static void button_init(const button_t *b)
{
    LL_GPIO_SetPinPull(GPIOB, b->pin, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOB, b->pin, LL_GPIO_MODE_INPUT);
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
    snprintf(s, sizeof s, "click %lu  move %lu", (unsigned long)click.count, (unsigned long)move.count);
    text(54, s);
    SSD1306_UpdateScreen();
}

int main(void)
{
    board_init();
    button_init(&click);
    button_init(&move);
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

        static uint32_t clicks_done, clicks_shown, moves_shown;
        if (click.count != clicks_done && !waiting) {
            clicks_done = click.count;
            if (linked) { ask(JOB_PRIMES, 0, LIMIT); draw(); }
        }
        if (click.count != clicks_shown || move.count != moves_shown) { // show a press at once
            clicks_shown = click.count;
            moves_shown = move.count;
            draw();
        }

        // Screen stopped answering (a loose wire?): set it up again, every 2 seconds.
        static uint32_t screen_try;
        if (!oled_i2c_ok() && millis() - screen_try > 2000) {
            oled_i2c_init();
            SSD1306_Init();
            screen_try = millis();
        }

        if (core_step()) { // 4 times a second
            if (!waiting) ask(JOB_HELLO, 0, 0);
            draw();
        }
    }
}
