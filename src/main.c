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
        
        /* BME280 humidity is a 16-bit unsigned raw value in registers 0xFD/0xFE. */
        uint8_t rh_percent = (uint8_t)(humidity_raw * 100UL / 65535UL);
        
        humidity_log_sample(rh_percent);

        /* Small delay between readings to avoid excessive sensor access */
        volatile uint32_t wfi = 1;
        while(wfi--){};
    }
}
