#include "drivers/pcspkr.h"
#include "arch/x86_64/cpu.h"

#define PIT_COMMAND  0x43
#define PIT_CHANNEL2 0x42
#define PPI_PORT_B   0x61
#define PIT_BASE_HZ  1193182u

/* Speaker data enable (bit 1) and timer 2 gate (bit 0) on PPI port B. */
#define PPI_SPEAKER_DATA 0x02
#define PPI_TIMER2_GATE  0x01

static void pcspkr_stop(void) {
    uint8_t pb = inb(PPI_PORT_B);
    outb(PPI_PORT_B, (uint8_t)(pb & ~(PPI_SPEAKER_DATA | PPI_TIMER2_GATE)));
}

void pcspkr_init(void) {
    pcspkr_stop();
}

static void pcspkr_start(uint32_t frequency_hz) {
    uint32_t divisor = PIT_BASE_HZ / frequency_hz;
    if (divisor == 0)
        divisor = 1;
    if (divisor > 65535)
        divisor = 65535;

    /* Channel 2, lobyte/hibyte, mode 3 (square wave), binary counter. */
    outb(PIT_COMMAND, 0xB6);
    outb(PIT_CHANNEL2, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL2, (uint8_t)((divisor >> 8) & 0xFF));

    uint8_t pb = inb(PPI_PORT_B);
    outb(PPI_PORT_B, (uint8_t)(pb | PPI_SPEAKER_DATA | PPI_TIMER2_GATE));
}

void pcspkr_tone(uint32_t frequency_hz, uint32_t duration_ms) {
    if (frequency_hz < 20 || frequency_hz > 20000 || duration_ms == 0)
        return;

    pcspkr_start(frequency_hz);

    /* Approximate busy-wait (~3 io_wait loops per microsecond on typical x86
       and VM CPUs). Independent of PIT IRQ0 so it works even with IF=0. */
    uint32_t loops = duration_ms * 3000u;
    for (uint32_t i = 0; i < loops; ++i)
        io_wait();

    pcspkr_stop();
}

void pcspkr_beep(void) {
    pcspkr_tone(880, 110);
}

void pcspkr_boot_chime(void) {
    pcspkr_tone(523, 90);  /* C5 */
    pcspkr_tone(659, 90);  /* E5 */
    pcspkr_tone(784, 150); /* G5 */
}
