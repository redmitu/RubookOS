#ifndef RUBOOK_ARCH_X86_64_CPU_H
#define RUBOOK_ARCH_X86_64_CPU_H

#include <stdint.h>

typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rbx, rdx, rcx, rax;
    uint64_t vector;
    uint64_t error_code;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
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
static inline void io_wait(void) { outb(0x80, 0); }
static inline void cpu_sti(void)  { __asm__ volatile ("sti"); }
static inline void cpu_cli(void)  { __asm__ volatile ("cli"); }
static inline void cpu_halt(void) { __asm__ volatile ("hlt"); }

void cpu_halt_forever(void);
void cpu_reboot_port(void);
void system_shutdown(void);
void system_reboot(void);

void exception_handler(idt_regs_t *regs);
void irq_handler(idt_regs_t *regs);

#endif
