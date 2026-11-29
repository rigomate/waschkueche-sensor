#ifndef BOARD_H
#define BOARD_H

#include "sam3n.h"

/* SAM3N-EK TM020GDZ18 / ILI9225B, 176 x 220
 *
 * LCD pin  Signal   MCU
 * 2        NCS      PA30  SPI NPCS2  (peripheral B)
 * 3        SCL      PA14  SPI SPCK   (peripheral A)
 * 4        SDA      PA13  SPI MOSI   (peripheral A)
 * 5        RS       PA28  GPIO
 * 6        NRESET   PA29  GPIO
 *
 * Backlight AAT3193 EN/SET is PC13.
 */

#define PIN_SPI_MOSI   13u
#define PIN_SPI_SPCK   14u
#define PIN_LCD_RS     28u
#define PIN_LCD_RESET  29u
#define PIN_LCD_CS     30u
#define PIN_LCD_BL     13u

/* BME280 TWI/SMBUS pins */
#define PIN_BME_SDA    3u
#define PIN_BME_SCL    4u

#define LCD_WIDTH  176
#define LCD_HEIGHT 220

#define SPI_LCD_NPCS 2u

static inline void gpio_set(Pio *pio, uint32_t pin)
{
    pio->SODR = BIT(pin);
}

static inline void gpio_clr(Pio *pio, uint32_t pin)
{
    pio->CODR = BIT(pin);
}

#endif
