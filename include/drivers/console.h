#ifndef RUBOOK_DRIVERS_CONSOLE_H
#define RUBOOK_DRIVERS_CONSOLE_H

#include <stddef.h>
#include <stdint.h>

#define CONSOLE_WIDTH  80
#define CONSOLE_HEIGHT 25

void console_init(void);
void console_clear(void);
void console_set_color(uint8_t color);
void console_putc(char c);
void console_write(const char *s);
void console_write_dec(uint32_t value);
void console_backspace(void);

#endif
