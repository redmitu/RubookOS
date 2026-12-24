/* x86_64 IDT stubs and control primitives. */

.section .bss
.align 16
.global idt_table
.type idt_table, @object
idt_table:
    .skip 256 * 16
.size idt_table, . - idt_table

.align 16
.global idt_ptr
.type idt_ptr, @object
idt_ptr:
    .short 0
    .quad 0
.size idt_ptr, . - idt_ptr

.section .text
.code64
.global idt_flush
.type idt_flush, @function
idt_flush:
    lidt (%rdi)
    ret
.size idt_flush, . - idt_flush

.macro exc_noerr num
.global exc_\num
.type exc_\num, @function
exc_\num:
    pushq $0
    pushq $\num
    jmp interrupt_common
.size exc_\num, . - exc_\num
.endm

.macro exc_err num
.global exc_\num
.type exc_\num, @function
exc_\num:
    pushq $\num
    jmp interrupt_common
.size exc_\num, . - exc_\num
.endm

.macro irq_stub num, vector
.global irq_\num
.type irq_\num, @function
irq_\num:
    pushq $0
    pushq $\vector
    jmp interrupt_common
.size irq_\num, . - irq_\num
.endm

.irp num, 0,1,2,3,4,5,6,7
exc_noerr \num
.endr
exc_err 8
exc_noerr 9
exc_err 10
exc_err 11
exc_err 12
exc_err 13
exc_err 14
exc_noerr 15
exc_noerr 16
exc_err 17
.irp num, 18,19,20,21,22,23,24,25,26,27,28,29,30,31
exc_noerr \num
.endr

.irp num, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
irq_stub \num, (\num + 32)
.endr

.global isr_default
.type isr_default, @function
isr_default:
    iretq
.size isr_default, . - isr_default

.extern interrupt_handler
interrupt_common:
    pushq %rax
    pushq %rcx
    pushq %rdx
    pushq %rbx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    mov %rsp, %rdi
    call interrupt_handler

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rbx
    popq %rdx
    popq %rcx
    popq %rax
    add $16, %rsp       /* vector + error_code */
    iretq

.section .rodata
.align 8
.global isr_table
.type isr_table, @object
isr_table:
    .quad exc_0,  exc_1,  exc_2,  exc_3,  exc_4,  exc_5,  exc_6,  exc_7
    .quad exc_8,  exc_9,  exc_10, exc_11, exc_12, exc_13, exc_14, exc_15
    .quad exc_16, exc_17, exc_18, exc_19, exc_20, exc_21, exc_22, exc_23
    .quad exc_24, exc_25, exc_26, exc_27, exc_28, exc_29, exc_30, exc_31
    .quad irq_0,  irq_1,  irq_2,  irq_3,  irq_4,  irq_5,  irq_6,  irq_7
    .quad irq_8,  irq_9,  irq_10, irq_11, irq_12, irq_13, irq_14, irq_15
.size isr_table, . - isr_table

.section .text
.global cpu_halt_forever
.type cpu_halt_forever, @function
cpu_halt_forever:
    cli
1:
    hlt
    jmp 1b
.size cpu_halt_forever, . - cpu_halt_forever

.global cpu_reboot_port
.type cpu_reboot_port, @function
cpu_reboot_port:
    cli
    movb $0xFE, %al
    outb %al, $0x64
    jmp cpu_halt_forever
.size cpu_reboot_port, . - cpu_reboot_port
