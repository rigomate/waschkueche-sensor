#ifndef SYSTEM_H
#define SYSTEM_H

#include <stdint.h>

void system_init(void);
uint32_t system_millis(void);
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif
