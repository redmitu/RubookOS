#include "arch/x86_64/gdt.h"

extern void gdt_flush(void *ptr);
extern char gdt64_ptr[];

void gdt_init(void) {
    gdt_flush(gdt64_ptr);
}
