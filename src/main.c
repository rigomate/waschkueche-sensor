#include <stdint.h>
#include "humidity.h"
#include "ili9225.h"
#include "system.h"
#include "../include/bme280.h"

#define HUMIDITY_SAMPLE_INTERVAL_MS 600000u //10 minutes
//#define HUMIDITY_SAMPLE_INTERVAL_MS 600u

volatile uint8_t val = 0;

int main(void)
{
    system_init();
    ili9225_init();
    humidity_graph_init();
    bme280_init();

    uint32_t last_sample_ms = system_millis() - HUMIDITY_SAMPLE_INTERVAL_MS;
    for (;;) {
        uint32_t now = system_millis();
        if ((uint32_t)(now - last_sample_ms) >= HUMIDITY_SAMPLE_INTERVAL_MS) {
            uint16_t humidity_raw = bme280_read(BME_REG_HUMIDITY);
            uint8_t rh_percent = (uint8_t)(humidity_raw * 100UL / 65535UL);

            humidity_log_sample(rh_percent);
            last_sample_ms = now;
        }

        __asm volatile ("wfi");
    }
}
