#ifndef RUBOOK_DRIVERS_KEYBOARD_H
#define RUBOOK_DRIVERS_KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

void keyboard_init(void);
void keyboard_irq(void);
bool keyboard_getchar(char *out);
void keyboard_reset_buffer(void);

#endif
