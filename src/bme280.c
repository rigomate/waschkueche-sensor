#include "bme280.h"
#include "board.h"
#include "sam3n.h"
#include "system.h"
#include <stdbool.h>

#define BME280_I2C_ADDRESS 0x76u

#define BME280_REG_CHIP_ID   0xD0u
#define BME280_REG_RESET     0xE0u
#define BME280_REG_CTRL_HUM  0xF2u
#define BME280_REG_STATUS    0xF3u
#define BME280_REG_CTRL_MEAS 0xF4u
#define BME280_REG_CONFIG    0xF5u
#define BME280_CHIP_ID       0x60u

static bool twi_wait_for(uint32_t mask)
{
    uint32_t timeout = 100000u;

    while (timeout--) {
        uint32_t sr = TWI0->SR;
        if ((sr & (TWI_SR_NACK | TWI_SR_ARBLST)) != 0u) {
            return false;
        }
        if ((sr & mask) == mask) {
            return true;
        }
    }
    return false;
}

static bool twi_write_byte(uint8_t register_addr, uint8_t value)
{
    TWI0->MMR = TWI_MMR_DADR(BME280_I2C_ADDRESS) | TWI_MMR_IADRSZ_1_BYTE;
    TWI0->IADR = register_addr;

    if (!twi_wait_for(TWI_SR_TXRDY)) {
        return false;
    }
    TWI0->THR = value;
    if (!twi_wait_for(TWI_SR_TXRDY)) {
        return false;
    }

    TWI0->CR = TWI_CR_STOP;
    return twi_wait_for(TWI_SR_TXCOMP);
}

static bool twi_read_bytes(uint8_t register_addr, uint8_t *data, uint32_t length)
{
    uint32_t i;

    if (data == 0 || length == 0u) {
        return false;
    }

    TWI0->MMR = TWI_MMR_DADR(BME280_I2C_ADDRESS) |
                TWI_MMR_IADRSZ_1_BYTE | TWI_MMR_MREAD;
    TWI0->IADR = register_addr;
    TWI0->CR = TWI_CR_START;

    for (i = 0u; i < length; i++) {
        if (i + 1u == length) {
            TWI0->CR = TWI_CR_STOP;
        }
        if (!twi_wait_for(TWI_SR_RXRDY)) {
            return false;
        }
        data[i] = (uint8_t)TWI0->RHR;
    }

    return twi_wait_for(TWI_SR_TXCOMP);
}

void bme280_init(void)
{
    uint8_t chip_id;

    PIOA->ABSR &= ~(BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL));
    PIOA->PDR = BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL);
    PIOA->PUER = BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL);

    TWI0->CR = TWI_CR_SWRST | TWI_CR_MSDIS;
    TWI0->CR = TWI_CR_MSEN;

    /* 48 MHz, CKDIV=1, CLDIV=CHDIV=118 gives approximately 100 kHz. */
    TWI0->CWGR = 118u | (118u << 8) | (1u << 16);

    if (!twi_read_bytes(BME280_REG_CHIP_ID, &chip_id, 1u) ||
        chip_id != BME280_CHIP_ID) {
        return;
    }

    twi_write_byte(BME280_REG_RESET, 0xB6u);
    delay_ms(2u);

    /* Oversampling x1 for humidity, normal temperature/pressure mode. */
    twi_write_byte(BME280_REG_CTRL_HUM, 0x01u);
    twi_write_byte(BME280_REG_CTRL_MEAS, 0x27u);
    twi_write_byte(BME280_REG_CONFIG, 0x00u);
}

uint16_t bme280_read(uint16_t register_addr)
{
    uint8_t data[2];

    if (!twi_read_bytes((uint8_t)register_addr, data, 2u)) {
        return 0u;
    }
    return ((uint16_t)data[0] << 8) | (uint16_t)data[1];
}

uint16_t bme280_read_reg(uint16_t register_addr)
{
    return bme280_read(register_addr);
}
