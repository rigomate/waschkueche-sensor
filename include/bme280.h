#ifndef BME280_H_
#define BME280_H_

#include <stdint.h>

#define BME_REG_HUMIDITY        0x76

/*
 * BME280 sensor support for SAM3N-EK.
 *
 * TWI0 interface:
 *   PA3 = SDA (TWD0)
 *   PA4 = SCL (TWCK0) 
 */

void bme280_init(void);
uint16_t bme280_read(uint16_t register_addr);

#endif