# SAM3N-EK BME280 Humidity Monitor

Bare-metal CMake firmware for the Atmel **SAM3N-EK** 2.0" TFT (TM020GDZ18, **ILI9225B**, 176×220).

The firmware runs the ATSAM3N4C at 48 MHz, reads a BME280 sensor over TWI0, and displays temperature and humidity with a rolling humidity history graph.

## Current operation

- The top of the display shows only the current values, for example `20C 50%`. Temperature is rounded to whole degrees Celsius; humidity is shown as an integer percentage.
- The live values refresh every 5 seconds.
- The graph records humidity only, starting immediately and then once every 10 minutes. Its 150-pixel history holds approximately 25 hours of samples.
- The background is green at 60% RH or below, navy above 60% through 70%, and red above 70%.
- Temperature and humidity use BME280 calibration coefficients and Bosch compensation. Readings are skipped if the sensor read fails or the compensated temperature is outside the sensor's specified range.

## Wiring (as on the EK)

| LCD pin | Signal | MCU | Notes |
|---------|--------|-----|--------|
| 2 | NCS | PA30 | SPI NPCS2, peripheral B |
| 3 | SCL | PA14 | SPI clock, peripheral A |
| 4 | SDA | PA13 | SPI MOSI, peripheral A |
| 5 | RS | PA28 | GPIO, command=0 / data=1 |
| 6 | NRESET | PA29 | GPIO, active low |

Backlight is the AAT3193 on **PC13**. The firmware drives that pin high (board pull-up R64 also keeps the pump enabled).

SPI is mode 0, variable chip-select, ~12 MHz (`SCBR = 4` at 48 MHz MCK). Commands are 8-bit with RS low; GRAM and register values are 16-bit with RS high.

## BME280 wiring

| Sensor signal | MCU | Interface |
|---------------|-----|-----------|
| SDA | PA3 | TWI0 TWD0 |
| SCL | PA4 | TWI0 TWCK0 |

The driver uses the BME280 7-bit I2C address **0x76** and configures TWI0 for approximately 100 kHz.

## Build

Needs `arm-none-eabi-gcc`:

```sh
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build
```

Outputs `build/sam3n_ek_lcd.elf`, `.bin`, and `.hex`.

## Flash

J-Link / Atmel-ICE example:

```sh
openocd -f interface/cmsis-dap.cfg -f target/at91sam3XXX.cfg \
    -c "program build/sam3n_ek_lcd.elf verify reset exit"
```

Or SAM-BA over the on-board UART (PA9/PA10).
