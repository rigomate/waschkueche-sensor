#include "humidity.h"
#include "ili9225.h"
#include "system.h"

int main(void)
{
    system_init();
    ili9225_init();
    humidity_graph_init();

    for (;;) {
        /* Call once per minute when a sensor is wired:
         *   humidity_log_sample(rh_percent);
         */
    }
}
