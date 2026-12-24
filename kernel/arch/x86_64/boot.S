/* Multiboot2 entry -> 32-bit bootstrap -> long mode -> 64-bit higher-half kernel. */

.set MB2_MAGIC,      0xE85250D6
.set MB2_ARCH,       0
.set MB2_HEADER_LEN, mb2_header_end - mb2_header
.set MB2_CHECKSUM,   -(MB2_MAGIC + MB2_ARCH + MB2_HEADER_LEN)

.section .multiboot2
.align 8
mb2_header:
    .long MB2_MAGIC
    .long MB2_ARCH
    .long MB2_HEADER_LEN
    .long MB2_CHECKSUM
    .short 0
    .short 0
    .long 8
mb2_header_end:

.section .boot.text, "ax"
.code32
.global _start
.type _start, @function
_start:
    cli
    mov $boot_stack_top, %esp

    /* Save Multiboot2 handoff (physical). */
    mov %eax, %esi
    mov %ebx, %edi

    /* Check CPUID */
    pushfl
    popl %eax
    movl %eax, %ecx
    xorl $0x00200000, %eax
    pushl %eax
    popfl
    pushfl
    popl %eax
    pushl %ecx
    popfl
    cmpl %ecx, %eax
    je .no_long_mode

    movl $0x80000000, %eax
    cpuid
    cmpl $0x80000001, %eax
    jb .no_long_mode
    movl $0x80000001, %eax
    cpuid
    testl $(1 << 29), %edx
    jz .no_long_mode

    /* PML4[0] -> pdpt_low, PML4[511] -> pdpt_high */
    movl $pml4, %eax
    movl $pdpt_low, %ebx
    orl  $0x003, %ebx
    movl %ebx, (%eax)
    movl $0, 4(%eax)
    movl $pdpt_high, %ebx
    orl  $0x003, %ebx
    movl %ebx, 4088(%eax)
    movl $0, 4092(%eax)

    /* PDPT_LOW[0] -> pd_low */
    movl $pdpt_low, %eax
    movl $pd_low, %ebx
    orl  $0x003, %ebx
    movl %ebx, (%eax)
    movl $0, 4(%eax)

    /* PDPT_HIGH[510] -> pd_high (maps VA 0xFFFFFFFF80000000) */
    movl $pdpt_high, %eax
    movl $pd_high, %ebx
    orl  $0x003, %ebx
    movl %ebx, 4080(%eax)
    movl $0, 4084(%eax)

    /* Identity + higher-half map first 1 GiB using 2 MiB pages. */
    xorl %ecx, %ecx
1:
    movl %ecx, %eax
    shll $21, %eax
    orl  $0x083, %eax
    movl $pd_low, %ebx
    movl %eax, (%ebx, %ecx, 8)
    movl $0, 4(%ebx, %ecx, 8)
    movl $pd_high, %ebx
    movl %eax, (%ebx, %ecx, 8)
    movl $0, 4(%ebx, %ecx, 8)
    incl %ecx
    cmpl $512, %ecx
    jne 1b

    /* Load PML4 */
    movl $pml4, %eax
    movl %eax, %cr3

    /* Enable PAE */
    movl %cr4, %eax
    orl  $(1 << 5), %eax
    movl %eax, %cr4

    /* Enable long mode */
    movl $0xC0000080, %ecx
    rdmsr
    orl  $(1 << 8), %eax
    wrmsr

    /* Enable paging */
    movl %cr0, %eax
    orl  $(1 << 31), %eax
    movl %eax, %cr0

    lgdt gdt64_ptr_phys
    ljmp $0x08, $long_mode_entry_phys

.no_long_mode:
    movl $0xB8000, %ebx
    movl $0x4F4F4F4E, (%ebx)
    movl $0x4F344F36, 4(%ebx)
1:  hlt
    jmp 1b
.size _start, . - _start

.code64
long_mode_entry_phys:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    movabs $long_mode_entry_high, %rax
    jmp *%rax

.section .text
.code64
.global long_mode_entry_high
long_mode_entry_high:
    movabs $stack_top, %rsp
    xor %rbp, %rbp

    /* Reload GDT with higher-half pointer. */
    movabs $gdt64_ptr, %rax
    lgdt (%rax)
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    /* Reload CS */
    pushq $0x08
    movabs $1f, %rax
    pushq %rax
    lretq
1:
    movl %esi, %edi    /* multiboot magic (uint32) */
    movl %ebx, %esi    /* multiboot info phys (uint32, identity mapped) */
    xor %rbp, %rbp
    call kernel_main

.hang64:
    cli
    hlt
    jmp .hang64

.section .boot.bss, "aw", @nobits
.align 4096
pml4:      .skip 4096
pdpt_low:  .skip 4096
pdpt_high: .skip 4096
pd_low:    .skip 4096
pd_high:   .skip 4096
.align 16
boot_stack_bottom:
    .skip 16384
boot_stack_top:

.section .bss
.align 16
.global stack_bottom
stack_bottom:
    .skip 16384
.global stack_top
stack_top:

.section .boot.rodata, "a"
.align 8
gdt64_start:
    .quad 0x0000000000000000
    .quad 0x00AF9A000000FFFF  /* 64-bit code */
    .quad 0x00CF92000000FFFF  /* data */
gdt64_end:

gdt64_ptr_phys:
    .short gdt64_end - gdt64_start - 1
    .long gdt64_start          /* physical address (low VMA section) */

.section .rodata
.align 8
.global gdt64_ptr
gdt64_ptr:
    .short gdt64_end - gdt64_start - 1
    .quad gdt64_start
