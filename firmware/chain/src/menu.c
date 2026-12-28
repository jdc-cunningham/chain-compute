// Menu prototype for board 1. Move (PB0) scrolls. Click does nothing yet.
#include <stdio.h>
#include "main.h"
#include "ssd1306.h"

// ---- Easy things to change ----
#define STRIP_WIDTH 11   // letter strip on the left
#define ROW_HEIGHT  15   // distance between letters
static const uint8_t slide[] = { 44, 28, 16, 8, 3, 0 }; // distance left to go, one per frame

static core_t   remote;
static uint32_t remote_time;
static uint8_t  linked;

// Small live line under each name
static void cores_info(char *s, int n)
{
    if (linked) snprintf(s, n, "1:%02u%%  2:%02u%%", core.load, remote.load);
    else        snprintf(s, n, "1:%02u%%  2:--", core.load);
}
static void links_info(char *s, int n) { snprintf(s, n, linked ? "board 2 ok" : "no link"); }
static void timer_info(char *s, int n)
{
    unsigned t = millis() / 1000;
    snprintf(s, n, "%02u:%02u", t / 60 % 100, t % 60);
}

// The menu. The strip shows the letter, the big area shows the name (7 letters at most).
// An item with a second line of big text has no info line.
typedef struct {
    char letter;
    char *name, *name2;
    void (*info)(char *s, int n);
} item_t;
static const item_t items[] = {
    { 'H', "CHAIN",  "COMPUTE", 0 },
    { 'C', "CORES",  0, cores_info },
    { 'L', "LINKS",  0, links_info },
    { 'T', "TIMER",  0, timer_info },
};
#define ITEMS ((int)(sizeof items / sizeof items[0]))
static uint8_t selected;

// Draw text centered in the area right of the strip. Anything off screen is cut off.
static void centered(int y, char *s, FontDef_t *font)
{
    int length = 0;
    while (s[length]) length++;
    int left = STRIP_WIDTH + 4;
    SSD1306_GotoXY(left + (128 - left - length * font->width) / 2, y);
    SSD1306_Puts(s, font, 1);
}

static void draw_item(const item_t *item, int y)
{
    if (item->name2) {
        centered(y + 5, item->name, &Font_16x26);
        centered(y + 33, item->name2, &Font_16x26);
        return;
    }
    char s[20];
    item->info(s, sizeof s);
    centered(y + 12, item->name, &Font_16x26);
    centered(y + 45, s, &Font_6x10);
}

static void draw_strip(void)
{
    for (int i = 0; i < ITEMS; i++) {
        int y = 2 + i * ROW_HEIGHT, on = i == selected;
        if (on) // light box behind the selected letter
            for (int row = 0; row < ROW_HEIGHT; row++) SSD1306_DrawLine(0, y + row, STRIP_WIDTH - 1, y + row, 1);
        SSD1306_GotoXY(3, y + (ROW_HEIGHT - 10) / 2 + 1);
        SSD1306_Putc(items[i].letter, &Font_6x10, !on);
    }
    SSD1306_DrawLine(STRIP_WIDTH + 1, 0, STRIP_WIDTH + 1, 63, 1);
}

static void draw(void)
{
    SSD1306_Fill(0);
    draw_item(&items[selected], 0);
    draw_strip();
    SSD1306_UpdateScreen();
}

static void scroll(void)
{
    const item_t *old = &items[selected];
    selected = (selected + 1) % ITEMS;
    for (unsigned i = 0; i < sizeof slide; i++) {
        SSD1306_Fill(0);
        draw_item(old, slide[i] - 64);          // leaves at the top
        draw_item(&items[selected], slide[i]);  // comes in from below
        draw_strip();
        SSD1306_UpdateScreen();
    }
}

// Same debouncing as head.c, checked every ms by the tick interrupt.
static volatile uint8_t move_pressed;
void on_tick(void)
{
    static uint8_t level, down;
    if (!LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_0)) { if (level < 10) level++; }
    else if (level > 0) level--;
    if (level == 10 && !down) { down = 1; move_pressed = 1; }
    if (level == 0) down = 0;
}

int main(void)
{
    board_init();
    LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_0, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_0, LL_GPIO_MODE_INPUT);
    oled_i2c_init();
    uart_init(115200);
    SSD1306_Init();
    draw();

    while (1) {
        if (link_receive_status(&remote)) remote_time = millis();
        linked = remote_time && millis() - remote_time < 1000;
        if (move_pressed) { move_pressed = 0; scroll(); }
        if (core_step()) { link_send_command(0); draw(); }
    }
}
