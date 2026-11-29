#ifndef HUMIDITY_H
#define HUMIDITY_H

#include <stdint.h>

/* Sensor display and humidity history graph for the 176x220 ILI9225. */

void humidity_graph_init(void);
/* Refresh the displayed values without adding a graph point. */
void humidity_update_values(int16_t temperature_centi_c, uint8_t rh_percent);
/* Add a humidity graph point without changing the displayed values. */
void humidity_log_sample(uint8_t rh_percent);
uint8_t humidity_last_percent(void);

#endif
