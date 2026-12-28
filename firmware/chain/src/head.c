// Board 1: shows the numbers that arrive from board 2 on the OLED.
#include <stdio.h>
#include "main.h"
#include "ssd1306.h"

static void show(char *title, char *text)
{
    SSD1306_Fill(0);
    SSD1306_GotoXY(4, 2);
    SSD1306_Puts(title, &Font_6x10, 1);
    SSD1306_GotoXY(4, 26);
    SSD1306_Puts(text, &Font_16x26, 1);
    SSD1306_UpdateScreen();
}

static void show_number(uint8_t number)
{
    char text[4];
    snprintf(text, sizeof text, "%u", number);
    show("from board 2:", text);
}

int main(void)
{
    board_init();
    oled_i2c_init();
    uart_init(115200);
    SSD1306_Init();
    show("from board 2:", "...");

    uint8_t number;

    while (1) {
        // TODO: if a byte has arrived, show it.
        //       uart_receive(&number) returns 1 when it has put a new byte in number.
        //       Then call show_number(number).
        (void)number; (void)show_number; // delete this line once you use them
    }
}
