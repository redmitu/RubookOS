/* i386 IDT stubs and system control primitives. */

.section .bss
.align 8
.global idt_table
.type idt_table, @object
idt_table:
    .skip 256 * 8
.size idt_table, . - idt_table

.align 8
.global idt_ptr
.type idt_ptr, @object
idt_ptr:
    .short 0
    .long 0
.size idt_ptr, . - idt_ptr

.section .text
.global idt_flush
.type idt_flush, @function
idt_flush:
    movl 4(%esp), %eax
    lidt (%eax)
    ret
.size idt_flush, . - idt_flush

/* Exceptions that push an error code: 8, 10, 11, 12, 13, 14, 17. */
.macro exc_err num
.global exc_\num
.type exc_\num, @function
exc_\num:
    pushl $\num
    jmp interrupt_common
.size exc_\num, . - exc_\num
.endm

/* Exceptions that do not push an error code. */
.macro exc_noerr num
.global exc_\num
.type exc_\num, @function
exc_\num:
    pushl $0
    pushl $\num
    jmp interrupt_common
.size exc_\num, . - exc_\num
.endm

.macro irq_stub num, vector
.global irq_\num
.type irq_\num, @function
irq_\num:
    pushl $0
    pushl $\vector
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
    iret
.size isr_default, . - isr_default

.extern interrupt_handler
interrupt_common:
    pushal
    pushl %esp
    call interrupt_handler
    addl $4, %esp
    popal
    addl $8, %esp      /* discard error_code and vector */
    iret

/* Interrupt table exposed so idt.c can install the stubs. */
.section .rodata
.align 4
.global isr_table
.type isr_table, @object
isr_table:
    .long exc_0,  exc_1,  exc_2,  exc_3,  exc_4,  exc_5,  exc_6,  exc_7
    .long exc_8,  exc_9,  exc_10, exc_11, exc_12, exc_13, exc_14, exc_15
    .long exc_16, exc_17, exc_18, exc_19, exc_20, exc_21, exc_22, exc_23
    .long exc_24, exc_25, exc_26, exc_27, exc_28, exc_29, exc_30, exc_31
    .long irq_0,  irq_1,  irq_2,  irq_3,  irq_4,  irq_5,  irq_6,  irq_7
    .long irq_8,  irq_9,  irq_10, irq_11, irq_12, irq_13, irq_14, irq_15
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
    /* Keyboard controller CPU reset pulse. */
    cli
    movb $0xFE, %al
    outb %al, $0x64
    /* If that did not reset the machine, fall into a safe halt. */
    jmp cpu_halt_forever
.size cpu_reboot_port, . - cpu_reboot_port
