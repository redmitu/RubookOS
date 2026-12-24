/* Flat 4 GiB kernel/user segmentation for i386 protected mode. */
.section .rodata
.align 8
gdt_start:
    .quad 0x0000000000000000               /* 0x00: null */
    .quad 0x00CF9A000000FFFF               /* 0x08: kernel code */
    .quad 0x00CF92000000FFFF               /* 0x10: kernel data */
    .quad 0x00CFFA000000FFFF               /* 0x18: user code (ring 3, for future) */
    .quad 0x00CFF20000000FFFF               /* 0x20: user data (ring 3, for future) */
gdt_end:

.align 8
.global gdt_ptr
.type gdt_ptr, @object
gdt_ptr:
    .short gdt_end - gdt_start - 1
    .long gdt_start
.size gdt_ptr, . - gdt_ptr

.section .text
.global gdt_flush
.type gdt_flush, @function
gdt_flush:
    movl 4(%esp), %eax
    lgdt (%eax)

    movl $0x10, %eax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    /* Far jump reloads CS with the new kernel code selector. */
    ljmp $0x08, $1f
1:
    ret
.size gdt_flush, . - gdt_flush
