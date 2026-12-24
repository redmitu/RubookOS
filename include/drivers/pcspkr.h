#ifndef RUBOOK_DRIVERS_PCSPKR_H
#define RUBOOK_DRIVERS_PCSPKR_H

#include <stdint.h>

/* PC speaker (PIT channel 2 square wave gated through PPI port B bit 0/1). */
void pcspkr_init(void);
void pcspkr_tone(uint32_t frequency_hz, uint32_t duration_ms);
void pcspkr_beep(void);
void pcspkr_boot_chime(void);

#endif
