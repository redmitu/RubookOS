#include "drivers/pit.h"
#include "drivers/pic.h"
#include "arch/x86_64/cpu.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_HZ  1193182u

static volatile uint32_t ticks = 0;

void pit_init(uint32_t frequency_hz) {
    uint32_t divisor = (frequency_hz == 0) ? 65535 : PIT_BASE_HZ / frequency_hz;
    if (divisor > 65535)
        divisor = 65535;

    /* Channel 0, lobyte/hibyte, rate generator (mode 3), binary counter. */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));

    pic_unmask(0); /* IRQ0 -> vector 32 */
}

void pit_on_tick(void) {
    ++ticks;
}

uint32_t pit_ticks(void) {
    return ticks;
}
