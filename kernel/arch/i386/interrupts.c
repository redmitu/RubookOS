#include "arch/i386/cpu.h"
#include "drivers/console.h"
#include "drivers/pic.h"
#include "drivers/pit.h"
#include "drivers/keyboard.h"

static const char hex_chars[] = "0123456789ABCDEF";

static void console_write_hex32(uint32_t value) {
    for (int shift = 28; shift >= 0; shift -= 4)
        console_putc(hex_chars[(value >> shift) & 0xF]);
}

static const char *exception_names[32] = {
    "Divide by zero", "Debug", "Non-maskable interrupt", "Breakpoint",
    "Overflow", "Bound range exceeded", "Invalid opcode", "Device not available",
    "Double fault", "Coprocessor segment overrun", "Invalid TSS",
    "Segment not present", "Stack segment fault", "General protection fault",
    "Page fault", "Reserved", "x87 floating-point exception",
    "Alignment check", "Machine check", "SIMD floating-point exception",
    "Virtualization exception", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved"
};

void exception_handler(idt_regs_t *regs) {
    uint32_t vec = regs->vector;
    const char *name = (vec < 32) ? exception_names[vec] : "Unknown exception";

    console_set_color(0x0C); /* light red */
    console_write("\n[KERNEL EXCEPTION] ");
    console_write(name);
    console_write(" (vector ");
    console_putc(hex_chars[(vec >> 4) & 0xF]);
    console_putc(hex_chars[vec & 0xF]);
    console_write(", error=0x");
    console_write_hex32(regs->error_code);
    console_write(") at EIP=0x");
    console_write_hex32(regs->eip);
    console_write("\nSystem halted.\n");
    console_set_color(0x0F);
    cpu_halt_forever();
}

static void unhandled_irq(uint8_t irq) {
    /* Mask an ownerless device so it cannot storm the CPU. */
    pic_mask(irq);
    console_write("[WARN] Unhandled IRQ ");
    console_putc(hex_chars[(irq / 10) % 10]);
    console_putc(hex_chars[irq % 10]);
    console_write(" (masked)\n");
}

void irq_handler(idt_regs_t *regs) {
    uint8_t irq = (uint8_t)(regs->vector - 32);

    /* A PIC may raise IRQ7/IRQ15 with no in-service bit set (spurious). */
    if (pic_is_spurious(irq))
        return;

    switch (irq) {
    case 0:
        pit_on_tick();
        break;
    case 1:
        keyboard_irq();
        break;
    default:
        unhandled_irq(irq);
        break;
    }
    pic_eoi(irq);
}

void interrupt_handler(idt_regs_t *regs) {
    if (regs->vector < 32)
        exception_handler(regs);
    else if (regs->vector < 48)
        irq_handler(regs);
}
