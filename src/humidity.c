#include "humidity.h"
#include "ili9225.h"

#define PLOT_X 20
#define PLOT_Y 56
#define PLOT_W 150
#define PLOT_H 140
#define HISTORY_LEN PLOT_W

#define COLOR_GRID   0x3186
#define COLOR_AXIS   COLOR_WHITE
#define COLOR_LINE   COLOR_CYAN
#define COLOR_VALUE  COLOR_YELLOW

static uint16_t s_background_color = COLOR_NAVY;
static uint8_t s_hist[HISTORY_LEN];
static uint16_t s_count;
static uint8_t s_last;
static uint8_t s_have_sample;

static uint16_t rh_to_y(uint8_t rh)
{
    if (rh > 100) {
        rh = 100;
    }
    return (uint16_t)(PLOT_Y + PLOT_H - 1u - ((uint32_t)rh * (PLOT_H - 1u)) / 100u);
}

static void format_value(char *buf, uint8_t rh, int valid)
{
    if (!valid) {
        buf[0] = '-';
        buf[1] = '-';
        buf[2] = '%';
        buf[3] = ' ';
        buf[4] = 0;
        return;
    }
    if (rh >= 100) {
        buf[0] = '1';
        buf[1] = '0';
        buf[2] = '0';
        buf[3] = '%';
        buf[4] = 0;
        return;
    }
    buf[0] = (rh >= 10) ? (char)('0' + rh / 10) : ' ';
    buf[1] = (char)('0' + (rh % 10));
    buf[2] = '%';
    buf[3] = ' ';
    buf[4] = 0;
}

static void draw_value(void)
{
    char text[5];
    format_value(text, s_last, s_have_sample);
    ili9225_draw_string(8, 20, text, COLOR_VALUE, s_background_color, 3);
}

static void draw_grid(void)
{
    static const uint8_t marks[] = {0, 25, 50, 75, 100};
    uint16_t i;

    ili9225_fill_rect(PLOT_X, PLOT_Y, PLOT_W, PLOT_H, s_background_color);

    for (i = 0; i < 5; i++) {
        uint16_t y = rh_to_y(marks[i]);
        ili9225_hline(PLOT_X, y, PLOT_W, COLOR_GRID);
    }

    ili9225_rect(PLOT_X - 1, PLOT_Y - 1, PLOT_W + 2, PLOT_H + 2, COLOR_AXIS);
}

static void draw_axis_labels(void)
{
    ili9225_draw_string(2, (uint16_t)(rh_to_y(100) - 2), "100", COLOR_WHITE, s_background_color, 1);
    ili9225_draw_string(8, (uint16_t)(rh_to_y(50) - 3), "50", COLOR_WHITE, s_background_color, 1);
    ili9225_draw_string(14, (uint16_t)(rh_to_y(0) - 6), "0", COLOR_WHITE, s_background_color, 1);
    ili9225_draw_string(PLOT_X, (uint16_t)(PLOT_Y + PLOT_H + 4), "25 Stunden", COLOR_WHITE, s_background_color, 1);
}

static void draw_trace(void)
{
    uint16_t i;
    uint16_t prev_y = 0;

    draw_grid();
    if (s_count == 0) {
        return;
    }

    for (i = 0; i < s_count; i++) {
        uint16_t x = (uint16_t)(PLOT_X + i);
        uint16_t y = rh_to_y(s_hist[i]);
        if (i > 0) {
            uint16_t y0 = prev_y;
            uint16_t y1 = y;
            if (y1 < y0) {
                uint16_t t = y0;
                y0 = y1;
                y1 = t;
            }
            ili9225_vline(x, y0, (uint16_t)(y1 - y0 + 1), COLOR_LINE);
        }
        ili9225_pixel(x, y, COLOR_LINE);
        prev_y = y;
    }
}

static void draw_screen(void)
{
    ili9225_fill(s_background_color);
    ili9225_draw_string(8, 4, "Luftfeuchtigkeit", COLOR_WHITE, s_background_color, 2);
    draw_value();
    draw_axis_labels();
    draw_trace();
}

void humidity_graph_init(void)
{
    uint16_t i;

    s_count = 0;
    s_last = 0;
    s_have_sample = 0;
    for (i = 0; i < HISTORY_LEN; i++) {
        s_hist[i] = 0;
    }

    s_background_color = COLOR_NAVY;
    draw_screen();
}

static uint8_t set_current_value(uint8_t rh_percent)
{
    uint16_t background_color;
    uint8_t background_changed;

    if (rh_percent > 100) {
        rh_percent = 100;
    }

    background_color = (rh_percent > 50u) ? COLOR_RED : COLOR_NAVY;
    background_changed = (background_color != s_background_color);
    s_background_color = background_color;

    s_last = rh_percent;
    s_have_sample = 1;
    return background_changed;
}

void humidity_update_value(uint8_t rh_percent)
{
    if (set_current_value(rh_percent)) {
        draw_screen();
    } else {
        draw_value();
    }
}

void humidity_log_sample(uint8_t rh_percent)
{
    uint16_t i;
    uint8_t background_changed;

    if (rh_percent > 100u) {
        rh_percent = 100u;
    }

    background_changed = set_current_value(rh_percent);

    if (s_count < HISTORY_LEN) {
        s_hist[s_count++] = rh_percent;
    } else {
        for (i = 1; i < HISTORY_LEN; i++) {
            s_hist[i - 1] = s_hist[i];
        }
        s_hist[HISTORY_LEN - 1] = rh_percent;
    }

    if (background_changed) {
        draw_screen();
    } else {
        draw_value();
        draw_trace();
    }
}

uint8_t humidity_last_percent(void)
{
    return s_last;
}
