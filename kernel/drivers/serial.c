#include "drivers/serial.h"
#include "arch/x86_64/cpu.h"

#define COM1 0x3F8

/* COM1 at 115200 baud, 8N1, no interrupts (polling only). */
void serial_init(void) {
    outb(COM1 + 1, 0x00);   /* disable interrupts */
    outb(COM1 + 3, 0x80);   /* DLAB = 1: access divisor latch */
    outb(COM1 + 0, 0x01);   /* divisor low  = 1 (115200 baud) */
    outb(COM1 + 1, 0x00);   /* divisor high = 0 */
    outb(COM1 + 3, 0x03);   /* 8 data bits, no parity, 1 stop bit, DLAB = 0 */
    outb(COM1 + 2, 0xC7);   /* enable FIFO, clear FIFOs */
    outb(COM1 + 4, 0x0B);   /* DTR + RTS, OUT2 enabled */
}

void serial_putc(char c) {
    /* Bound the wait so a missing serial device never hangs the kernel. */
    for (uint32_t i = 0; i < 100000; ++i) {
        if (inb(COM1 + 5) & 0x20)
            break;
    }
    outb(COM1 + 0, (uint8_t)c);
}

void serial_write(const char *s) {
    while (*s) {
        if (*s == '\n')
            serial_putc('\r');
        serial_putc(*s++);
    }
}
