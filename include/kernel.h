#ifndef RUBOOK_KERNEL_H
#define RUBOOK_KERNEL_H

#include <stdint.h>

void kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info);
void shell_init(void);
void shell_run(void);

#endif
