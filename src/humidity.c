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
static int16_t s_temperature_centi_c;
static uint8_t s_have_sample;

static uint16_t rh_to_y(uint8_t rh)
{
    if (rh > 100) {
        rh = 100;
    }
    return (uint16_t)(PLOT_Y + PLOT_H - 1u - ((uint32_t)rh * (PLOT_H - 1u)) / 100u);
}

static void append_number(char *buf, uint16_t *index, uint32_t value)
{
    if (value >= 100u) {
        buf[(*index)++] = (char)('0' + value / 100u);
    }
    if (value >= 10u) {
        buf[(*index)++] = (char)('0' + (value / 10u) % 10u);
    }
    buf[(*index)++] = (char)('0' + value % 10u);
}

static void draw_values(void)
{
    char text[16];
    uint16_t index = 0;
    uint32_t temperature;

    if (s_have_sample) {
        int32_t temp_centi = s_temperature_centi_c;
        if (temp_centi < 0) {
            text[index++] = '-';
            temp_centi = -temp_centi;
        }
        temperature = ((uint32_t)temp_centi + 50u) / 100u;
        append_number(text, &index, temperature);
    } else {
        text[index++] = '-';
        text[index++] = '-';
    }

    text[index++] = 'C';
    text[index++] = ' ';
    if (s_have_sample) {
        append_number(text, &index, s_last);
    } else {
        text[index++] = '-';
        text[index++] = '-';
    }
    text[index++] = '%';
    text[index] = 0;

    ili9225_draw_string(7, 16, text, COLOR_VALUE, s_background_color, 3);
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
    draw_values();
    draw_axis_labels();
    draw_trace();
}

void humidity_graph_init(void)
{
    uint16_t i;

    s_count = 0;
    s_last = 0;
    s_temperature_centi_c = 0;
    s_have_sample = 0;
    for (i = 0; i < HISTORY_LEN; i++) {
        s_hist[i] = 0;
    }

    s_background_color = COLOR_NAVY;
    draw_screen();
}

static uint8_t set_current_values(int16_t temperature_centi_c, uint8_t rh_percent)
{
    uint16_t background_color;
    uint8_t background_changed;

    if (rh_percent > 100) {
        rh_percent = 100;
    }

    if (rh_percent > 70u) {
        background_color = COLOR_RED;
    } else if (rh_percent > 60u) {
        background_color = COLOR_NAVY;
    } else {
        background_color = COLOR_GREEN;
    }
    background_changed = (background_color != s_background_color);
    s_background_color = background_color;

    s_last = rh_percent;
    s_temperature_centi_c = temperature_centi_c;
    s_have_sample = 1;
    return background_changed;
}

void humidity_update_values(int16_t temperature_centi_c, uint8_t rh_percent)
{
    if (set_current_values(temperature_centi_c, rh_percent)) {
        draw_screen();
    } else {
        draw_values();
    }
}

void humidity_log_sample(uint8_t rh_percent)
{
    uint16_t i;

    if (rh_percent > 100u) {
        rh_percent = 100u;
    }

    if (s_count < HISTORY_LEN) {
        s_hist[s_count++] = rh_percent;
    } else {
        for (i = 1; i < HISTORY_LEN; i++) {
            s_hist[i - 1] = s_hist[i];
        }
        s_hist[HISTORY_LEN - 1] = rh_percent;
    }

    draw_trace();
}

uint8_t humidity_last_percent(void)
{
    return s_last;
}
