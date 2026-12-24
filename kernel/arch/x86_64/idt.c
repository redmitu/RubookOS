#include "arch/x86_64/idt.h"

extern void idt_flush(idt_ptr_t *ptr);
extern uint64_t isr_table[];
extern uint8_t idt_table[];
extern idt_ptr_t idt_ptr;
extern void isr_default(void);

static void idt_set_gate(uint8_t vector, uint64_t handler) {
    idt_gate_t *gate = &((idt_gate_t *)idt_table)[vector];
    gate->offset_low  = (uint16_t)(handler & 0xFFFF);
    gate->selector    = 0x08;
    gate->ist         = 0;
    gate->type_attr   = 0x8E; /* present, ring 0, 64-bit interrupt gate */
    gate->offset_mid  = (uint16_t)((handler >> 16) & 0xFFFF);
    gate->offset_high = (uint32_t)((handler >> 32) & 0xFFFFFFFF);
    gate->zero        = 0;
}

void idt_init(void) {
    uint64_t def = (uint64_t)&isr_default;
    for (int i = 0; i < IDT_ENTRIES; ++i)
        idt_set_gate((uint8_t)i, def);

    for (int i = 0; i < 48; ++i)
        idt_set_gate((uint8_t)i, isr_table[i]);

    idt_ptr.limit = (uint16_t)(IDT_ENTRIES * sizeof(idt_gate_t) - 1);
    idt_ptr.base  = (uint64_t)idt_table;
    idt_flush(&idt_ptr);
}
