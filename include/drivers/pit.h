#ifndef RUBOOK_DRIVERS_PIT_H
#define RUBOOK_DRIVERS_PIT_H

#include <stdint.h>

void pit_init(uint32_t frequency_hz);
void pit_on_tick(void);
uint32_t pit_ticks(void);

#endif
