#ifndef BME280_H_
#define BME280_H_

#include <stdint.h>
#include <stdbool.h>

#define BME_REG_HUMIDITY        0xFD

/*
 * BME280 sensor support for SAM3N-EK.
 *
 * TWI0 interface:
 *   PA3 = SDA (TWD0)
 *   PA4 = SCL (TWCK0) 
 */

void bme280_init(void);
uint16_t bme280_read(uint16_t register_addr);
/* Returns false if initialization, calibration, or the sensor read failed. */
bool bme280_read_humidity_percent(uint8_t *humidity_percent);
bool bme280_read_compensated(int16_t *temperature_centi_c,
                             uint8_t *humidity_percent);

#endif