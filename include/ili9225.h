#ifndef ILI9225_H
#define ILI9225_H

#include <stdint.h>
#include "board.h"

#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x0200
#define COLOR_BLUE    0x001F
#define COLOR_CYAN    0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_YELLOW  0xFFE0
#define COLOR_ORANGE  0xFD20
#define COLOR_NAVY    0x000F

void ili9225_init(void);
void ili9225_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ili9225_fill(uint16_t color);
void ili9225_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili9225_pixel(uint16_t x, uint16_t y, uint16_t color);
void ili9225_hline(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void ili9225_vline(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void ili9225_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili9225_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint16_t scale);
void ili9225_draw_string(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint16_t scale);

#endif
