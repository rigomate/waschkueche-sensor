#include <stdint.h>
#include "humidity.h"
#include "ili9225.h"
#include "system.h"
#include "../include/bme280.h"

#define HUMIDITY_VALUE_REFRESH_INTERVAL_MS 5000u
#define HUMIDITY_GRAPH_INTERVAL_MS 600000u

volatile uint8_t val = 0;

int main(void)
{
    system_init();
    ili9225_init();
    humidity_graph_init();
    bme280_init();

    uint32_t now = system_millis();
    uint32_t last_value_refresh_ms = now - HUMIDITY_VALUE_REFRESH_INTERVAL_MS;
    uint32_t last_graph_sample_ms = now - HUMIDITY_GRAPH_INTERVAL_MS;

    for (;;) {
        now = system_millis();
        if ((uint32_t)(now - last_value_refresh_ms) >= HUMIDITY_VALUE_REFRESH_INTERVAL_MS) {
            int16_t temperature_centi_c;
            uint8_t rh_percent;
            bool reading_valid = bme280_read_compensated(&temperature_centi_c,
                                                         &rh_percent);
            last_value_refresh_ms = now;

            if (reading_valid) {
                humidity_update_values(temperature_centi_c, rh_percent);

                if ((uint32_t)(now - last_graph_sample_ms) >= HUMIDITY_GRAPH_INTERVAL_MS) {
                    humidity_log_sample(rh_percent);
                    last_graph_sample_ms = now;
                }
            }
        }

        __asm volatile ("wfi");
    }
}
