#include "ili9225.h"
#include "system.h"

int main(void)
{
    const uint16_t scale = 4;
    const uint16_t text_w = (uint16_t)(5u * 6u * scale); /* 5 glyphs, 6 columns each */
    const uint16_t text_h = (uint16_t)(7u * scale);
    const uint16_t x = (uint16_t)((LCD_WIDTH - text_w) / 2);
    const uint16_t y = (uint16_t)((LCD_HEIGHT - text_h) / 2);

    system_init();
    ili9225_init();

    ili9225_fill(COLOR_NAVY);
    ili9225_draw_string(x, y, "hello", COLOR_WHITE, COLOR_NAVY, scale);

    for (;;) {
    }
}
