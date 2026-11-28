#ifndef HUMIDITY_H
#define HUMIDITY_H

#include <stdint.h>

/*
 * Humidity history graph for the 176x220 ILI9225.
 *
 * Call humidity_log_sample() once per minute with relative humidity
 * in percent (0-100). The sensor itself is not read here.
 */

void humidity_graph_init(void);
void humidity_log_sample(uint8_t rh_percent);
uint8_t humidity_last_percent(void);

#endif
