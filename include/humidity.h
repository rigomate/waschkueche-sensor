#ifndef HUMIDITY_H
#define HUMIDITY_H

#include <stdint.h>

/* Humidity display for the 176x220 ILI9225. Values are relative humidity (0-100). */

void humidity_graph_init(void);
/* Refresh the displayed value without adding a graph point. */
void humidity_update_value(uint8_t rh_percent);
/* Add a graph point and update the displayed value. */
void humidity_log_sample(uint8_t rh_percent);
uint8_t humidity_last_percent(void);

#endif
