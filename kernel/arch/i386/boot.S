/* Multiboot2 entry point. GRUB enters in 32-bit protected mode. */
.set MB2_MAGIC, 0xE85250D6
.set MB2_ARCH,  0
.set MB2_HEADER_LEN, mb2_header_end - mb2_header
.set MB2_CHECKSUM, -(MB2_MAGIC + MB2_ARCH + MB2_HEADER_LEN)

/* Header must be 8-byte aligned and within the first 32 KiB of the image. */
.section .multiboot2
.align 8
mb2_header:
    .long MB2_MAGIC
    .long MB2_ARCH
    .long MB2_HEADER_LEN
    .long MB2_CHECKSUM
    /* End tag */
    .short 0
    .short 0
    .long 8
mb2_header_end:

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .text
.global _start
.type _start, @function
.extern kernel_main
.extern gdt_flush
.extern gdt_ptr
_start:
    cli
    mov $stack_top, %esp
    xor %ebp, %ebp

    /* Save Multiboot2 handoff values in callee-saved registers. */
    mov %eax, %esi      /* EAX = boot magic */
    mov %ebx, %edi      /* EBX = Multiboot2 info structure */

    /* Install our own flat 4 GiB GDT before running C code. */
    mov $gdt_ptr, %eax
    push %eax
    call gdt_flush
    add $4, %esp

    push %edi
    push %esi
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang

.size _start, . - _start
