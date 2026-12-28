// Board 1: the Cores screen.
// Move  (PB0) picks a core. Click (PB1) starts or stops its job.
#include <stdio.h>
#include "main.h"
#include "ssd1306.h"

static core_t   remote;         // last status from board 2
static uint32_t remote_time;    // when it arrived
static uint8_t  remote_seen;
static uint8_t  want_remote;    // what we want board 2 to do
static uint8_t  selected;       // 0 = core 1, 1 = core 2

// Checked every ms by the tick interrupt, so presses aren't missed while drawing.
// level climbs while the pin is low and falls while it is high. The button only counts as
// down at 10 and up again at 0, so bounces of a few ms make no difference.
typedef struct { uint32_t pin; uint8_t level, down; volatile uint8_t pressed; } button_t;
static button_t move = { .pin = LL_GPIO_PIN_0 }, click = { .pin = LL_GPIO_PIN_1 };

static void button_tick(button_t *b, int low)
{
    if (low) { if (b->level < 10) b->level++; }
    else     { if (b->level > 0)  b->level--; }
    if (b->level == 10 && !b->down) { b->down = 1; b->pressed = 1; }
    if (b->level == 0) b->down = 0;
}

void on_tick(void)
{
    button_tick(&move,  !LL_GPIO_IsInputPinSet(GPIOB, move.pin)); // active low
    button_tick(&click, !LL_GPIO_IsInputPinSet(GPIOB, click.pin));
}

// Returns 1 once per press.
static int pressed(button_t *b)
{
    if (!b->pressed) return 0;
    b->pressed = 0;
    return 1;
}

static void text(int x, int y, char *s)
{
    SSD1306_GotoXY(x, y);
    SSD1306_Puts(s, &Font_6x10, 1);
}

static void draw_core(int index, int y, const core_t *c)
{
    char s[24];
    snprintf(s, sizeof s, "%c%d", selected == index ? '>' : ' ', index + 1);
    text(0, y, s);
    if (!c) { text(18, y, "no link"); return; }

    // 72 pixel wide bar
    SSD1306_DrawLine(18, y, 91, y, 1);
    SSD1306_DrawLine(18, y + 8, 91, y + 8, 1);
    SSD1306_DrawLine(18, y, 18, y + 8, 1);
    SSD1306_DrawLine(91, y, 91, y + 8, 1);
    for (int x = 0; x < c->load * 72 / 100; x++) SSD1306_DrawLine(19 + x, y, 19 + x, y + 8, 1);

    snprintf(s, sizeof s, "%s%02u%%", c->load > 99 ? "" : " ", c->load);
    text(98, y, s);
    if (c->working) snprintf(s, sizeof s, "primes: %u", c->primes);
    else            snprintf(s, sizeof s, "idle");
    text(18, y + 11, s);
}

static void draw(void)
{
    char s[24];
    int linked = remote_seen && millis() - remote_time < 1000;
    SSD1306_Fill(0);
    text(0, 0, "CORES");
    snprintf(s, sizeof s, "%6lus", (unsigned long)(millis() / 1000));
    text(86, 0, s);
    draw_core(0, 15, &core);
    draw_core(1, 41, linked ? &remote : 0);
    SSD1306_UpdateScreen();
}

int main(void)
{
    board_init();
    LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_0, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_1, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_0, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_1, LL_GPIO_MODE_INPUT);
    oled_i2c_init();
    uart_init(115200);
    SSD1306_Init();

    while (1) {
        int redraw = 0;
        if (pressed(&move)) { selected = !selected; redraw = 1; }
        if (pressed(&click)) {
            if (selected == 0) core_set_working(!core.working);
            else               want_remote = !want_remote;
            redraw = 1;
        }
        if (link_receive_status(&remote)) { remote_seen = 1; remote_time = millis(); }
        if (core_step()) {
            link_send_command(want_remote); // repeated, so a lost byte or a restart fixes itself
            redraw = 1;
        }
        if (redraw) draw();
    }
}
