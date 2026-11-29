#include <stdint.h>
#include "humidity.h"
#include "ili9225.h"
#include "system.h"
#include "../include/bme280.h"

volatile uint8_t val = 0;

int main(void)
{
    system_init();
    ili9225_init();
    humidity_graph_init();
    bme280_init();

    for (;;) {
        /* Read real humidity from BME280 sensor and log to graph */
        uint16_t humidity_raw = bme280_read(BME_REG_HUMIDITY);
        
        /* Convert raw BME280 humidity register value (0x76) to percentage using standard conversion */
        /* RH% = (raw * 50 / 32768) - based on BME280 register 0x76 values */
        uint8_t rh_percent = (humidity_raw > 0) ? ((uint8_t)(humidity_raw * 50UL / 32768)) : 0;
        
        humidity_log_sample(rh_percent);

        /* Small delay between readings to avoid excessive sensor access */
        volatile uint32_t wfi = 1;
        while(wfi--){};
    }
}
