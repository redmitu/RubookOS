#include "drivers/pic.h"
#include "arch/x86_64/cpu.h"

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1

#define PIC_EOI 0x20

void pic_remap(void) {
    /* Start initialization of both cascaded PICs. */
    outb(PIC1_CMD, 0x11); /* ICW1: edge triggered, cascade, ICW4 needed */
    io_wait();
    outb(PIC2_CMD, 0x11);
    io_wait();

    outb(PIC1_DATA, 0x20); /* ICW2: master IRQs -> vectors 0x20..0x27 */
    io_wait();
    outb(PIC2_DATA, 0x28); /* ICW2: slave IRQs  -> vectors 0x28..0x2F */
    io_wait();

    outb(PIC1_DATA, 0x04); /* ICW3: slave connected to master IRQ2 */
    io_wait();
    outb(PIC2_DATA, 0x02); /* ICW3: slave cascade identity */
    io_wait();

    outb(PIC1_DATA, 0x01); /* ICW4: 8086 mode */
    io_wait();
    outb(PIC2_DATA, 0x01);
    io_wait();

    /* Do not inherit firmware IRQ masks: mask every line and let each driver
       explicitly unmask the IRQ it owns (PIT -> IRQ0, keyboard -> IRQ1). */
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void pic_eoi(uint8_t irq) {
    if (irq >= 8)
        outb(PIC2_CMD, PIC_EOI);
    outb(PIC1_CMD, PIC_EOI);
}

void pic_mask(uint8_t irq) {
    uint16_t port = (irq < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)(1u << (irq % 8));
    outb(port, (uint8_t)(inb(port) | bit));
}

void pic_unmask(uint8_t irq) {
    uint16_t port = (irq < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)(1u << (irq % 8));
    outb(port, (uint8_t)(inb(port) & ~bit));
}

bool pic_is_spurious(uint8_t irq) {
    uint16_t cmd = (irq < 8) ? PIC1_CMD : PIC2_CMD;
    /* OCW3 RR=1, RIS=1: the NEXT read from the command port returns ISR
       (the data port always returns IMR). */
    outb(cmd, 0x0B);
    io_wait();
    return !(inb(cmd) & (1u << (irq % 8)));
}
