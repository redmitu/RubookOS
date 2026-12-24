/* 64-bit GDT helpers. */

.section .text
.code64
.global gdt_flush
.type gdt_flush, @function
gdt_flush:
    lgdt (%rdi)
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    pushq $0x08
    leaq 1f(%rip), %rax
    pushq %rax
    lretq
1:
    ret
.size gdt_flush, . - gdt_flush
