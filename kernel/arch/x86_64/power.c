#include "arch/x86_64/cpu.h"
#include "drivers/console.h"
#include "drivers/serial.h"

void system_shutdown(void) {
    /* ISA/VM poweroff ports. Unsupported ports simply ignore the write. */
    outw(0x604, 0x2000);  /* QEMU */
    outw(0xB004, 0x2000); /* Bochs */
    outw(0x4004, 0x3400); /* VirtualBox */

    /* If the VM did not power off (e.g. VMware without ACPI S5 yet), stop
       cleanly instead of triple-faulting and rebooting. */
    console_set_color(0x0A);
    console_write("\nIt is now safe to power off RubookOS.\n");
    console_set_color(0x0F);
    cpu_halt_forever();
}

void system_reboot(void) {
    cpu_reboot_port();
    console_write("Reboot via keyboard controller failed.\n");
    cpu_halt_forever();
}
