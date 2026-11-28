# SAM3N-EK ILI9225B LCD

Bare-metal CMake firmware for the Atmel **SAM3N-EK** 2.0" TFT (TM020GDZ18, **ILI9225B**, 176×220).

After reset it clocks the ATSAM3N4C to 48 MHz, brings up SPI to the panel, and cycles solid red / green / blue plus a color-bar test pattern.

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
