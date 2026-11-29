#include "humidity.h"
#include "ili9225.h"
#include "system.h"
#include "bme280.h"

volatile uint8_t val = 0;
int main(void)
{
    system_init();
    ili9225_init();
    humidity_graph_init();
    bme280_init();

    for (;;) {
        /* Call once per minute when a sensor is wired:
         *   humidity_log_sample(rh_percent);
         */
         humidity_log_sample(val);

         val++;
         if (val > 100) {
            val = 0;
         }
    }
}
