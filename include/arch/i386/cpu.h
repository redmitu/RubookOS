#ifndef RUBOOK_ARCH_I386_CPU_H
#define RUBOOK_ARCH_I386_CPU_H

#include <stdint.h>

/* Interrupt register frame pushed by the assembly stubs. */
typedef struct {
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t vector;
    uint32_t error_code;
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t user_esp;
    uint32_t user_ss;
} idt_regs_t;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

static inline void cpu_sti(void) {
    __asm__ volatile ("sti");
}

static inline void cpu_cli(void) {
    __asm__ volatile ("cli");
}

static inline void cpu_halt(void) {
    __asm__ volatile ("hlt");
}

/* Assembly primitives (see arch/i386/idt.S). */
void cpu_halt_forever(void);
void cpu_reboot_port(void);

/* Try VM poweroff ports; if none respond, halt safely with interrupts off. */
void system_shutdown(void);
/* Pulse the keyboard controller / reset vector. */
void system_reboot(void);

/* Called from assembly exception/IRQ stubs. */
void exception_handler(idt_regs_t *regs);
void irq_handler(idt_regs_t *regs);

#endif
