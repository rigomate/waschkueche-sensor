#include "bme280.h"
#include "board.h"
#include "sam3n.h"
#include "system.h"
#include <stdbool.h>

#define BME280_ADDR_PRIMARY   0x76u
#define BME280_ADDR_SECONDARY 0x77u

#define BME280_REG_CHIP_ID   0xD0u
#define BME280_REG_RESET     0xE0u
#define BME280_REG_CALIB_T1  0x88u
#define BME280_REG_CALIB_H2  0xE1u
#define BME280_REG_STATUS    0xF3u
#define BME280_REG_CTRL_HUM  0xF2u
#define BME280_REG_CTRL_MEAS 0xF4u
#define BME280_REG_CONFIG    0xF5u
#define BME280_REG_DATA      0xF7u
#define BME280_CHIP_ID       0x60u
#define BME280_STATUS_IM_UPDATE BIT(0)
#define BME280_STATUS_MEASURING BIT(3)

typedef struct {
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4;
    int16_t dig_H5;
    int8_t dig_H6;
} Bme280Calibration;

static Bme280Calibration s_calibration;
static bool s_calibration_valid;
static uint8_t s_i2c_addr = BME280_ADDR_PRIMARY;

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static int16_t read_s16_le(const uint8_t *data)
{
    return (int16_t)read_u16_le(data);
}

static int16_t sign_extend_12(uint16_t value)
{
    int16_t signed_value = (int16_t)(value << 4);
    return (int16_t)(signed_value >> 4);
}

static bool twi_wait_for(uint32_t mask)
{
    uint32_t timeout = 100000u;

    while (timeout--) {
        uint32_t sr = TWI0->SR;
        if ((sr & (TWI_SR_NACK | TWI_SR_ARBLST)) != 0u) {
            TWI0->CR = TWI_CR_STOP;
            return false;
        }
        if ((sr & mask) == mask) {
            return true;
        }
    }
    TWI0->CR = TWI_CR_STOP;
    return false;
}

static bool twi_write_byte(uint8_t register_addr, uint8_t value)
{
    TWI0->MMR = TWI_MMR_DADR(s_i2c_addr) | TWI_MMR_IADRSZ_1_BYTE;
    TWI0->IADR = register_addr;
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

    TWI0->MMR = TWI_MMR_DADR(s_i2c_addr) |
                TWI_MMR_IADRSZ_1_BYTE | TWI_MMR_MREAD;
    TWI0->IADR = register_addr;

    /* Single-byte reads must raise START and STOP together so the last
     * (only) byte is NACKed. Multi-byte reads STOP before the last RXRDY. */
    if (length == 1u) {
        TWI0->CR = TWI_CR_START | TWI_CR_STOP;
    } else {
        TWI0->CR = TWI_CR_START;
    }

    for (i = 0u; i < length; i++) {
        if (length > 1u && i + 1u == length) {
            TWI0->CR = TWI_CR_STOP;
        }
        if (!twi_wait_for(TWI_SR_RXRDY)) {
            return false;
        }
        data[i] = (uint8_t)TWI0->RHR;
    }

    return twi_wait_for(TWI_SR_TXCOMP);
}

static bool wait_for_status_clear(uint8_t mask)
{
    uint8_t status;
    uint8_t timeout = 50u;

    while (timeout--) {
        if (!twi_read_bytes(BME280_REG_STATUS, &status, 1u)) {
            return false;
        }
        if ((status & mask) == 0u) {
            return true;
        }
        delay_ms(2u);
    }
    return false;
}

static bool read_calibration(void)
{
    uint8_t calib_t[26];
    uint8_t calib_h[7];
    uint16_t h4;
    uint16_t h5;

    if (!twi_read_bytes(BME280_REG_CALIB_T1, calib_t, sizeof(calib_t)) ||
        !twi_read_bytes(BME280_REG_CALIB_H2, calib_h, sizeof(calib_h))) {
        return false;
    }

    s_calibration.dig_T1 = read_u16_le(&calib_t[0]);
    s_calibration.dig_T2 = read_s16_le(&calib_t[2]);
    s_calibration.dig_T3 = read_s16_le(&calib_t[4]);
    s_calibration.dig_H1 = calib_t[25];
    s_calibration.dig_H2 = read_s16_le(&calib_h[0]);
    s_calibration.dig_H3 = calib_h[2];

    h4 = ((uint16_t)calib_h[3] << 4) | (calib_h[4] & 0x0Fu);
    h5 = ((uint16_t)calib_h[5] << 4) | (calib_h[4] >> 4);
    s_calibration.dig_H4 = sign_extend_12(h4);
    s_calibration.dig_H5 = sign_extend_12(h5);
    s_calibration.dig_H6 = (int8_t)calib_h[6];
    return true;
}

/* Bosch BME280 32-bit integer compensation, datasheet appendix. */
static bool compensate_temperature(uint32_t adc_temperature, int32_t *t_fine,
                                   int16_t *temperature_centi_c)
{
    int32_t adc = (int32_t)adc_temperature;
    int32_t var1;
    int32_t var2;
    int32_t temperature;

    var1 = ((((adc >> 3) - ((int32_t)s_calibration.dig_T1 << 1))) *
            (int32_t)s_calibration.dig_T2) >> 11;
    var2 = (((((adc >> 4) - (int32_t)s_calibration.dig_T1) *
              ((adc >> 4) - (int32_t)s_calibration.dig_T1)) >> 12) *
            (int32_t)s_calibration.dig_T3) >> 14;
    *t_fine = var1 + var2;
    temperature = (*t_fine * 5 + 128) >> 8;
    if (temperature < -4000 || temperature > 8500) {
        return false;
    }

    *temperature_centi_c = (int16_t)temperature;
    return true;
}

static uint32_t compensate_humidity(uint16_t adc_humidity, int32_t t_fine)
{
    int32_t value;

    value = t_fine - 76800;
    value = (((((int32_t)adc_humidity << 14) -
               ((int32_t)s_calibration.dig_H4 << 20) -
               ((int32_t)s_calibration.dig_H5 * value)) + 16384) >> 15) *
            (((((((value * (int32_t)s_calibration.dig_H6) >> 10) *
                 (((value * (int32_t)s_calibration.dig_H3) >> 11) + 32768)) >> 10) +
               2097152) * (int32_t)s_calibration.dig_H2 + 8192) >> 14);
    value = value - (((((value >> 15) * (value >> 15)) >> 7) *
                      (int32_t)s_calibration.dig_H1) >> 4);

    if (value < 0) {
        value = 0;
    } else if (value > 419430400) {
        value = 419430400;
    }

    return (uint32_t)(value >> 12);
}

static bool probe_chip(uint8_t addr)
{
    uint8_t chip_id;

    s_i2c_addr = addr;
    return twi_read_bytes(BME280_REG_CHIP_ID, &chip_id, 1u) &&
           chip_id == BME280_CHIP_ID;
}

void bme280_init(void)
{
    s_calibration_valid = false;

    PIOA->PUER = BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL);
    PIOA->MDER = BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL);
    PIOA->ABSR &= ~(BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL));
    PIOA->PDR = BIT(PIN_BME_SDA) | BIT(PIN_BME_SCL);

    TWI0->CR = TWI_CR_SWRST;
    delay_us(100u);
    TWI0->CR = TWI_CR_MSEN;
    /* 48 MHz, CKDIV=1, CLDIV=CHDIV=118 ≈ 100 kHz. */
    TWI0->CWGR = 118u | (118u << 8) | (1u << 16);

    if (!probe_chip(BME280_ADDR_PRIMARY) &&
        !probe_chip(BME280_ADDR_SECONDARY)) {
        return;
    }

    if (!twi_write_byte(BME280_REG_RESET, 0xB6u)) {
        return;
    }
    delay_ms(10u);
    if (!wait_for_status_clear(BME280_STATUS_IM_UPDATE)) {
        return;
    }

    if (!read_calibration()) {
        return;
    }

    /* Humidity oversampling must be written before CTRL_MEAS. */
    if (!twi_write_byte(BME280_REG_CTRL_HUM, 0x01u) ||
        !twi_write_byte(BME280_REG_CONFIG, 0x00u) ||
        !twi_write_byte(BME280_REG_CTRL_MEAS, 0x27u)) {
        return;
    }
    delay_ms(30u);
    s_calibration_valid = true;
}

bool bme280_read_compensated(int16_t *temperature_centi_c,
                             uint8_t *humidity_percent)
{
    uint8_t data[8];
    uint32_t adc_temperature;
    uint16_t adc_humidity;
    uint32_t humidity_q10;
    int32_t t_fine;

    if (!s_calibration_valid || temperature_centi_c == 0 ||
        humidity_percent == 0) {
        return false;
    }

    if (!wait_for_status_clear(BME280_STATUS_MEASURING) ||
        !twi_read_bytes(BME280_REG_DATA, data, sizeof(data))) {
        return false;
    }

    /* Burst from 0xF7: press[3], temp[3], hum[2]. */
    adc_temperature = ((uint32_t)data[3] << 12) |
                      ((uint32_t)data[4] << 4) |
                      ((uint32_t)data[5] >> 4);
    adc_humidity = ((uint16_t)data[6] << 8) | data[7];

    if (adc_temperature == 0x80000u || adc_humidity == 0x8000u) {
        return false;
    }

    if (!compensate_temperature(adc_temperature, &t_fine,
                                temperature_centi_c)) {
        return false;
    }

    humidity_q10 = compensate_humidity(adc_humidity, t_fine);
    *humidity_percent = (uint8_t)((humidity_q10 + 512u) >> 10);
    if (*humidity_percent > 100u) {
        *humidity_percent = 100u;
    }
    return true;
}

bool bme280_read_humidity_percent(uint8_t *humidity_percent)
{
    int16_t temperature_centi_c;

    return bme280_read_compensated(&temperature_centi_c, humidity_percent);
}
