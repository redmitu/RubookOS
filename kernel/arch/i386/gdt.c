#include "arch/i386/gdt.h"

extern void gdt_flush(void *gdt_ptr);
extern char gdt_ptr[];

void gdt_init(void) {
    gdt_flush(gdt_ptr);
}
