#include "arch/i386/idt.h"

extern void idt_flush(idt_ptr_t *ptr);
extern uint32_t isr_table[];
extern uint8_t idt_table[];
extern idt_ptr_t idt_ptr;
extern uint32_t isr_default;

static void idt_set_gate(uint8_t vector, uint32_t handler) {
    idt_gate_t *gate = &((idt_gate_t *)idt_table)[vector];
    gate->offset_low  = (uint16_t)(handler & 0xFFFF);
    gate->selector    = 0x08;       /* kernel code segment */
    gate->zero        = 0;
    gate->type_attr   = 0x8E;       /* present, ring 0, 32-bit interrupt gate */
    gate->offset_high = (uint16_t)((handler >> 16) & 0xFFFF);
}

void idt_init(void) {
    for (int i = 0; i < IDT_ENTRIES; ++i)
        idt_set_gate((uint8_t)i, (uint32_t)&isr_default);

    /* Vectors 0..31: CPU exceptions; 32..47: remapped PIC IRQs. */
    for (int i = 0; i < 48; ++i)
        idt_set_gate((uint8_t)i, isr_table[i]);

    idt_ptr.limit = IDT_ENTRIES * sizeof(idt_gate_t) - 1;
    idt_ptr.base  = (uint32_t)idt_table;
    idt_flush(&idt_ptr);
}
