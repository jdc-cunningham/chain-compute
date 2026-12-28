// OLED drawing. The screen is 128 wide and 64 high. (0, 0) is the top left corner,
// x goes right and y goes DOWN.
//
// Drawing only changes a picture in RAM. Nothing appears until SSD1306_UpdateScreen().

#include "main.h"
#include "ssd1306.h"

int main(void)
{
    board_init();
    SSD1306_Init();

    // A border around the whole screen
    SSD1306_DrawLine(0, 0, 127, 0, 1);
    SSD1306_DrawLine(0, 63, 127, 63, 1);
    SSD1306_DrawLine(0, 0, 0, 63, 1);
    SSD1306_DrawLine(127, 0, 127, 63, 1);

    // Each letter is 16 wide and 26 high. To center: x = (128 - letters * 16) / 2
    SSD1306_GotoXY(24, 5);
    SSD1306_Puts("CHAIN", &Font_16x26, 1);
    SSD1306_GotoXY(8, 33);
    SSD1306_Puts("COMPUTE", &Font_16x26, 1);

    // YOUR TURN: draw something here. Some things to try:
    //   SSD1306_DrawPixel(x, y, 1);
    //   SSD1306_DrawCircle(x, y, radius, 1);
    //   SSD1306_DrawLine(x0, y0, x1, y1, 1);

    SSD1306_UpdateScreen();

    while (1) {
    }
}
