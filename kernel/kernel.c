#include "kernel.h"
#include "arch/x86_64/cpu.h"
#include "arch/x86_64/gdt.h"
#include "arch/x86_64/idt.h"
#include "drivers/console.h"
#include "drivers/serial.h"
#include "drivers/pic.h"
#include "drivers/pit.h"
#include "drivers/keyboard.h"
#include "drivers/pcspkr.h"
#include "drivers/ata.h"

static void show_banner(void) {
    console_write("  ____  _   _ ____   ___   ___  _  __\n");
    console_write(" |  _ \\| | | | __ ) / _ \\ / _ \\| |/ /\n");
    console_write(" | |_) | | | |  _ \\| | | | | | | ' / \n");
    console_write(" |  _ <| |_| | |_) | |_| | |_| | . \\ \n");
    console_write(" |_| \\_\\\\___/|____/ \\___/ \\___/|_|\\_\\\n");
    console_write("\n");
    console_write("             RubookOS 0.3.0\n");
    console_write("     x86_64 long mode kernel (Live CD)\n\n");
}

void kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info) {
    (void)multiboot_info;

    serial_init();
    console_init();
    show_banner();

    serial_write("RubookOS 0.3.0: kernel entered.\n");

    if (multiboot_magic == 0x36D76289) {
        console_write("[ OK ] GRUB Multiboot2 handoff detected.\n");
        serial_write("[ OK ] Multiboot2 magic valid.\n");
    } else {
        console_write("[WARN] Unexpected boot magic.\n");
        serial_write("[WARN] Unexpected boot magic.\n");
    }

    /* The GDT was already loaded by boot.S before entering C. */
    gdt_init();
    console_write("[ OK ] GDT loaded (flat 4 GiB segments).\n");

    idt_init();
    pic_remap();
    console_write("[ OK ] IDT + PIC remap (IRQs 0x20..0x2F).\n");

    pit_init(100);
    console_write("[ OK ] PIT timer (100 Hz, IRQ0).\n");

    pcspkr_init();
    console_write("[ OK ] PC speaker (PIT channel 2 + alert tones).\n");

    keyboard_init();
    console_write("[ OK ] PS/2 keyboard (IRQ1).\n");

    if (ata_disk_present())
        console_write("[ OK ] ATA disk detected (master).\n");

    console_write("[ OK ] VGA text console and COM1 serial logging.\n\n");
    console_write("Type 'help' for commands. No Linux kernel underneath.\n\n");
    serial_write("RubookOS kernel initialization complete.\n");

    /* Interrupts are now fully vectored, so hlt sleeps safely until the next
       timer tick or keypress. This replaces the old sti;hlt triple fault. */
    cpu_sti();
    pcspkr_boot_chime();
    shell_init();

    for (;;) {
        cpu_halt();
        shell_run();
    }
}
