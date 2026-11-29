#include "bme280.h"
#include "board.h"
#include "sam3n.h"
#include "system.h"
#include <stdbool.h>

#define BME280_I2C_ADDRESS 0x76u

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

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static int16_t read_s16_le(const uint8_t *data)
{
    int32_t value = read_u16_le(data);
    if ((value & 0x8000) != 0) {
        value -= 0x10000;
    }
    return (int16_t)value;
}

static int16_t sign_extend_12(uint16_t value)
{
    int32_t signed_value = value & 0x0FFFu;
    if ((signed_value & 0x0800) != 0) {
        signed_value -= 0x1000;
    }
    return (int16_t)signed_value;
}

static int8_t sign_extend_8(uint8_t value)
{
    int16_t signed_value = value;
    if ((signed_value & 0x80) != 0) {
        signed_value -= 0x100;
    }
    return (int8_t)signed_value;
}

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

static bool wait_for_status_clear(uint8_t mask)
{
    uint8_t status;
    uint8_t timeout = 20u;

    while (timeout--) {
        if (!twi_read_bytes(BME280_REG_STATUS, &status, 1u)) {
            return false;
        }
        if ((status & mask) == 0u) {
            return true;
        }
        delay_ms(1u);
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
    s_calibration.dig_H6 = sign_extend_8(calib_h[6]);
    return true;
}

static bool compensate_temperature(uint32_t adc_temperature, int32_t *t_fine,
                                   int16_t *temperature_centi_c)
{
    int64_t var1;
    int64_t var2;
    int64_t delta;
    int64_t fine;
    int64_t temperature;

    delta = (int64_t)(adc_temperature >> 3) -
            ((int64_t)s_calibration.dig_T1 * 2);
    var1 = (delta * s_calibration.dig_T2) >> 11;

    delta = (int64_t)(adc_temperature >> 4) - s_calibration.dig_T1;
    var2 = (((delta * delta) >> 12) * s_calibration.dig_T3) >> 14;
    fine = var1 + var2;
    if (fine < INT32_MIN || fine > INT32_MAX) {
        return false;
    }

    *t_fine = (int32_t)fine;
    temperature = (fine * 5 + 128) >> 8;
    if (temperature < -4000 || temperature > 8500) {
        return false;
    }

    *temperature_centi_c = (int16_t)temperature;
    return true;
}

static uint32_t compensate_humidity(uint16_t adc_humidity, int32_t t_fine)
{
    int64_t value;
    int64_t factor;
    int64_t fine = (int64_t)t_fine - 76800;

    value = (((((int64_t)adc_humidity * 16384) -
               ((int64_t)s_calibration.dig_H4 * 1048576) -
               ((int64_t)s_calibration.dig_H5 * fine)) + 16384) >> 15);
    factor = (((((fine * s_calibration.dig_H6) >> 10) *
                (((fine * s_calibration.dig_H3) >> 11) + 32768)) >> 10) +
              2097152);
    factor = ((factor * s_calibration.dig_H2 + 8192) >> 14);
    value *= factor;
    value -= (((((value >> 15) * (value >> 15)) >> 7) *
               s_calibration.dig_H1) >> 4);

    if (value < 0) {
        value = 0;
    } else if (value > 419430400) {
        value = 419430400;
    }

    return (uint32_t)(value >> 12);
}

void bme280_init(void)
{
    uint8_t chip_id;

    s_calibration_valid = false;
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

    if (!twi_write_byte(BME280_REG_RESET, 0xB6u)) {
        return;
    }
    if (!wait_for_status_clear(BME280_STATUS_IM_UPDATE)) {
        return;
    }

    if (!read_calibration()) {
        return;
    }

    /* Configure before starting normal-mode measurements. */
    if (!twi_write_byte(BME280_REG_CTRL_HUM, 0x01u) ||
        !twi_write_byte(BME280_REG_CONFIG, 0x00u) ||
        !twi_write_byte(BME280_REG_CTRL_MEAS, 0x27u)) {
        return;
    }
    delay_ms(30u);
    s_calibration_valid = true;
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

bool bme280_read_compensated(int16_t *temperature_centi_c,
                             uint8_t *humidity_percent)
{
    uint8_t data[8];
    uint32_t adc_temperature;
    uint16_t adc_humidity;
    uint32_t humidity_q10;
    int32_t t_fine;

    if (!s_calibration_valid || temperature_centi_c == 0 ||
        humidity_percent == 0 ||
        !twi_read_bytes(BME280_REG_DATA, data, sizeof(data))) {
        return false;
    }

/*    adc_temperature = ((uint32_t)data[0] << 12) |
                      ((uint32_t)data[1] << 4) |
                      ((uint32_t)data[2] >> 4);
*/
    adc_temperature =
        ((uint32_t)data[3] << 12) |
        ((uint32_t)data[4] << 4)  |
        ((uint32_t)data[5] >> 4);
    adc_humidity = ((uint16_t)data[6] << 8) | data[7];

    if (adc_temperature == 0x80000u) {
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
