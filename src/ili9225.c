#include "ili9225.h"
#include "system.h"

#define REG_DRIVER_OUTPUT  0x01
#define REG_LCD_AC_DRIVE   0x02
#define REG_ENTRY_MODE     0x03
#define REG_DISP_CTRL1     0x07
#define REG_BLANK_PERIOD   0x08
#define REG_FRAME_CYCLE    0x0B
#define REG_INTERFACE      0x0C
#define REG_OSC_CTRL       0x0F
#define REG_POWER_CTRL1    0x10
#define REG_POWER_CTRL2    0x11
#define REG_POWER_CTRL3    0x12
#define REG_POWER_CTRL4    0x13
#define REG_POWER_CTRL5    0x14
#define REG_VCI_RECYCLE    0x15
#define REG_RAM_ADDR_X     0x20
#define REG_RAM_ADDR_Y     0x21
#define REG_GRAM           0x22
#define REG_GATE_SCAN      0x30
#define REG_VERT_SCROLL1   0x31
#define REG_VERT_SCROLL2   0x32
#define REG_VERT_SCROLL3   0x33
#define REG_PARTIAL_POS1   0x34
#define REG_PARTIAL_POS2   0x35
#define REG_H_WIN_END      0x36
#define REG_H_WIN_START    0x37
#define REG_V_WIN_END      0x38
#define REG_V_WIN_START    0x39
#define REG_GAMMA1         0x50
#define REG_GAMMA2         0x51
#define REG_GAMMA3         0x52
#define REG_GAMMA4         0x53
#define REG_GAMMA5         0x54
#define REG_GAMMA6         0x55
#define REG_GAMMA7         0x56
#define REG_GAMMA8         0x57
#define REG_GAMMA9         0x58
#define REG_GAMMA10        0x59

static void spi_cs_config(uint32_t bits16)
{
    uint32_t csr = SPI_CSR_NCPHA | SPI_CSR_CSAAT | SPI_CSR_SCBR(4) | SPI_CSR_DLYBS(1);
    if (bits16) {
        csr |= SPI_CSR_BITS_16;
    }
    SPI->CSR[SPI_LCD_NPCS] = csr;
}

static uint16_t spi_xfer16(uint16_t value)
{
    while ((SPI->SR & SPI_SR_TDRE) == 0) {
    }
    SPI->TDR = (uint32_t)value | SPI_MR_PCS(SPI_PCS_NPCS2);
    while ((SPI->SR & SPI_SR_RDRF) == 0) {
    }
    return (uint16_t)SPI->RDR;
}

static uint8_t spi_xfer8(uint8_t value)
{
    while ((SPI->SR & SPI_SR_TDRE) == 0) {
    }
    SPI->TDR = (uint32_t)value | SPI_MR_PCS(SPI_PCS_NPCS2);
    while ((SPI->SR & SPI_SR_RDRF) == 0) {
    }
    return (uint8_t)SPI->RDR;
}

static void lcd_cmd(uint8_t cmd)
{
    gpio_clr(PIOA, PIN_LCD_RS);
    spi_cs_config(0);
    spi_xfer8(cmd);
}

static void lcd_data16(uint16_t data)
{
    gpio_set(PIOA, PIN_LCD_RS);
    spi_cs_config(1);
    spi_xfer16(data);
}

static void lcd_write_reg(uint8_t reg, uint16_t value)
{
    lcd_cmd(reg);
    lcd_data16(value);
}

static void lcd_pins_init(void)
{
    /* RS and RESET as GPIO outputs, idle high. */
    PIOA->PER = BIT(PIN_LCD_RS) | BIT(PIN_LCD_RESET);
    PIOA->OER = BIT(PIN_LCD_RS) | BIT(PIN_LCD_RESET);
    PIOA->SODR = BIT(PIN_LCD_RS) | BIT(PIN_LCD_RESET);

    /* MOSI / SPCK = peripheral A, NPCS2 = peripheral B. */
    PIOA->ABSR &= ~(BIT(PIN_SPI_MOSI) | BIT(PIN_SPI_SPCK));
    PIOA->ABSR |= BIT(PIN_LCD_CS);
    PIOA->PDR = BIT(PIN_SPI_MOSI) | BIT(PIN_SPI_SPCK) | BIT(PIN_LCD_CS);

    /* Backlight SET/EN high (AAT3193). Pull-up R64 also keeps it on. */
    PIOC->PER = BIT(PIN_LCD_BL);
    PIOC->OER = BIT(PIN_LCD_BL);
    PIOC->SODR = BIT(PIN_LCD_BL);

    SPI->CR = SPI_CR_SPIDIS | SPI_CR_SWRST;
    SPI->MR = SPI_MR_MSTR | SPI_MR_MODFDIS | SPI_MR_PS | SPI_MR_PCS(SPI_PCS_NPCS2);
    spi_cs_config(0);
    SPI->CR = SPI_CR_SPIEN;
}

void ili9225_init(void)
{
    lcd_pins_init();

    gpio_set(PIOA, PIN_LCD_RESET);
    delay_ms(2);
    gpio_clr(PIOA, PIN_LCD_RESET);
    delay_ms(20);
    gpio_set(PIOA, PIN_LCD_RESET);
    delay_ms(50);

    /* Power-on sequence for the TM020GDZ18 / ILI9225B on SAM3N-EK. */
    lcd_write_reg(REG_POWER_CTRL1, 0x0000);
    lcd_write_reg(REG_POWER_CTRL2, 0x0000);
    lcd_write_reg(REG_POWER_CTRL3, 0x0000);
    lcd_write_reg(REG_POWER_CTRL4, 0x0000);
    lcd_write_reg(REG_POWER_CTRL5, 0x0000);
    delay_ms(40);

    lcd_write_reg(REG_POWER_CTRL2, 0x0018);
    lcd_write_reg(REG_POWER_CTRL3, 0x6121);
    lcd_write_reg(REG_POWER_CTRL4, 0x006F);
    lcd_write_reg(REG_POWER_CTRL5, 0x495F);
    lcd_write_reg(REG_POWER_CTRL1, 0x0800);
    delay_ms(10);
    lcd_write_reg(REG_POWER_CTRL2, 0x103B);
    delay_ms(50);

    lcd_write_reg(REG_DRIVER_OUTPUT, 0x011C);
    lcd_write_reg(REG_LCD_AC_DRIVE, 0x0100);
    lcd_write_reg(REG_ENTRY_MODE, 0x1030);
    lcd_write_reg(REG_DISP_CTRL1, 0x0000);
    lcd_write_reg(REG_BLANK_PERIOD, 0x0808);
    lcd_write_reg(REG_FRAME_CYCLE, 0x1100);
    lcd_write_reg(REG_INTERFACE, 0x0000);
    lcd_write_reg(REG_OSC_CTRL, 0x0D01);
    lcd_write_reg(REG_VCI_RECYCLE, 0x0020);
    lcd_write_reg(REG_RAM_ADDR_X, 0x0000);
    lcd_write_reg(REG_RAM_ADDR_Y, 0x0000);

    lcd_write_reg(REG_GATE_SCAN, 0x0000);
    lcd_write_reg(REG_VERT_SCROLL1, 0x00DB);
    lcd_write_reg(REG_VERT_SCROLL2, 0x0000);
    lcd_write_reg(REG_VERT_SCROLL3, 0x0000);
    lcd_write_reg(REG_PARTIAL_POS1, 0x00DB);
    lcd_write_reg(REG_PARTIAL_POS2, 0x0000);
    lcd_write_reg(REG_H_WIN_END, LCD_WIDTH - 1);
    lcd_write_reg(REG_H_WIN_START, 0x0000);
    lcd_write_reg(REG_V_WIN_END, LCD_HEIGHT - 1);
    lcd_write_reg(REG_V_WIN_START, 0x0000);

    lcd_write_reg(REG_GAMMA1, 0x0000);
    lcd_write_reg(REG_GAMMA2, 0x0808);
    lcd_write_reg(REG_GAMMA3, 0x080A);
    lcd_write_reg(REG_GAMMA4, 0x000A);
    lcd_write_reg(REG_GAMMA5, 0x0A08);
    lcd_write_reg(REG_GAMMA6, 0x0808);
    lcd_write_reg(REG_GAMMA7, 0x0000);
    lcd_write_reg(REG_GAMMA8, 0x0A00);
    lcd_write_reg(REG_GAMMA9, 0x0710);
    lcd_write_reg(REG_GAMMA10, 0x0710);

    lcd_write_reg(REG_DISP_CTRL1, 0x0012);
    delay_ms(50);
    lcd_write_reg(REG_DISP_CTRL1, 0x1017);
}

void ili9225_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    if (x0 > x1) {
        uint16_t t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y0 > y1) {
        uint16_t t = y0;
        y0 = y1;
        y1 = t;
    }
    if (x1 >= LCD_WIDTH) {
        x1 = LCD_WIDTH - 1;
    }
    if (y1 >= LCD_HEIGHT) {
        y1 = LCD_HEIGHT - 1;
    }

    lcd_write_reg(REG_H_WIN_END, x1);
    lcd_write_reg(REG_H_WIN_START, x0);
    lcd_write_reg(REG_V_WIN_END, y1);
    lcd_write_reg(REG_V_WIN_START, y0);
    lcd_write_reg(REG_RAM_ADDR_X, x0);
    lcd_write_reg(REG_RAM_ADDR_Y, y0);
}

static void lcd_write_pixels(uint32_t count, uint16_t color)
{
    lcd_cmd(REG_GRAM);
    gpio_set(PIOA, PIN_LCD_RS);
    spi_cs_config(1);
    while (count--) {
        spi_xfer16(color);
    }
}

void ili9225_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0 || h == 0) {
        return;
    }
    ili9225_set_window(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
    lcd_write_pixels((uint32_t)w * h, color);
}

void ili9225_fill(uint16_t color)
{
    ili9225_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void ili9225_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    ili9225_fill_rect(x, y, 1, 1, color);
}

void ili9225_hline(uint16_t x, uint16_t y, uint16_t w, uint16_t color)
{
    ili9225_fill_rect(x, y, w, 1, color);
}

void ili9225_vline(uint16_t x, uint16_t y, uint16_t h, uint16_t color)
{
    ili9225_fill_rect(x, y, 1, h, color);
}

void ili9225_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ili9225_hline(x, y, w, color);
    ili9225_hline(x, (uint16_t)(y + h - 1), w, color);
    ili9225_vline(x, y, h, color);
    ili9225_vline((uint16_t)(x + w - 1), y, h, color);
}

/* 5x7 glyphs, bit 0 = top of column. Index 0 is space, then 'a'..'z'. */
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* space */
    {0x20, 0x54, 0x54, 0x54, 0x78}, /* a */
    {0x7F, 0x48, 0x44, 0x44, 0x38}, /* b */
    {0x38, 0x44, 0x44, 0x44, 0x20}, /* c */
    {0x38, 0x44, 0x44, 0x48, 0x7F}, /* d */
    {0x38, 0x54, 0x54, 0x54, 0x18}, /* e */
    {0x08, 0x7E, 0x09, 0x01, 0x02}, /* f */
    {0x08, 0x54, 0x54, 0x54, 0x3C}, /* g */
    {0x7F, 0x08, 0x04, 0x04, 0x78}, /* h */
    {0x00, 0x44, 0x7D, 0x40, 0x00}, /* i */
    {0x20, 0x40, 0x44, 0x3D, 0x00}, /* j */
    {0x7F, 0x10, 0x28, 0x44, 0x00}, /* k */
    {0x00, 0x41, 0x7F, 0x40, 0x00}, /* l */
    {0x7C, 0x04, 0x18, 0x04, 0x78}, /* m */
    {0x7C, 0x08, 0x04, 0x04, 0x78}, /* n */
    {0x38, 0x44, 0x44, 0x44, 0x38}, /* o */
    {0x7C, 0x14, 0x14, 0x14, 0x08}, /* p */
    {0x08, 0x14, 0x14, 0x18, 0x7C}, /* q */
    {0x7C, 0x08, 0x04, 0x04, 0x08}, /* r */
    {0x48, 0x54, 0x54, 0x54, 0x20}, /* s */
    {0x04, 0x3F, 0x44, 0x40, 0x20}, /* t */
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, /* u */
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, /* v */
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, /* w */
    {0x44, 0x28, 0x10, 0x28, 0x44}, /* x */
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, /* y */
    {0x44, 0x64, 0x54, 0x4C, 0x44}, /* z */
};

static const uint8_t font_digit[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 2 */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 5 */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 8 */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 9 */
};

static const uint8_t font_pct[5] = {0x26, 0x16, 0x08, 0x64, 0x62};
static const uint8_t font_dash[5] = {0x08, 0x08, 0x08, 0x08, 0x08};

static const uint8_t *glyph_for(char c)
{
    if (c >= 'A' && c <= 'Z') {
        c = (char)(c - 'A' + 'a');
    }
    if (c == ' ') {
        return font5x7[0];
    }
    if (c >= 'a' && c <= 'z') {
        return font5x7[(c - 'a') + 1];
    }
    if (c >= '0' && c <= '9') {
        return font_digit[c - '0'];
    }
    if (c == '%') {
        return font_pct;
    }
    if (c == '-') {
        return font_dash;
    }
    return font5x7[0];
}

void ili9225_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint16_t scale)
{
    const uint8_t *g = glyph_for(c);
    if (scale == 0) {
        scale = 1;
    }

    for (uint16_t col = 0; col < 5; col++) {
        uint8_t bits = g[col];
        for (uint16_t row = 0; row < 7; row++) {
            uint16_t color = (bits & (1u << row)) ? fg : bg;
            ili9225_fill_rect((uint16_t)(x + col * scale), (uint16_t)(y + row * scale),
                              scale, scale, color);
        }
    }
}

void ili9225_draw_string(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint16_t scale)
{
    uint16_t advance = (uint16_t)(6u * scale);
    while (*s) {
        ili9225_draw_char(x, y, *s++, fg, bg, scale);
        x = (uint16_t)(x + advance);
    }
}
