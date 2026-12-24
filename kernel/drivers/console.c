#include "drivers/console.h"
#include "drivers/serial.h"
#include "arch/x86_64/cpu.h"
#include "lib/string.h"

#define VGA_MEMORY ((volatile uint16_t *)0xB8000)
#define VGA_CRTC_INDEX 0x3D4
#define VGA_CRTC_DATA  0x3D5

static size_t cursor_row = 0;
static size_t cursor_col = 0;
static uint8_t text_color = 0x0F; /* white on black */

static void console_update_cursor(void) {
    uint16_t pos = (uint16_t)(cursor_row * CONSOLE_WIDTH + cursor_col);
    outb(VGA_CRTC_INDEX, 0x0E);
    outb(VGA_CRTC_DATA, (uint8_t)(pos >> 8));
    outb(VGA_CRTC_INDEX, 0x0F);
    outb(VGA_CRTC_DATA, (uint8_t)(pos & 0xFF));
}

static void console_scroll(void) {
    for (size_t row = 1; row < CONSOLE_HEIGHT; ++row) {
        for (size_t col = 0; col < CONSOLE_WIDTH; ++col)
            VGA_MEMORY[(row - 1) * CONSOLE_WIDTH + col] =
                VGA_MEMORY[row * CONSOLE_WIDTH + col];
    }
    uint16_t blank = ((uint16_t)text_color << 8) | ' ';
    for (size_t col = 0; col < CONSOLE_WIDTH; ++col)
        VGA_MEMORY[(CONSOLE_HEIGHT - 1) * CONSOLE_WIDTH + col] = blank;
    cursor_row = CONSOLE_HEIGHT - 1;
}

void console_init(void) {
    console_clear();
}

void console_clear(void) {
    uint16_t blank = ((uint16_t)text_color << 8) | ' ';
    for (size_t i = 0; i < CONSOLE_WIDTH * CONSOLE_HEIGHT; ++i)
        VGA_MEMORY[i] = blank;
    cursor_row = 0;
    cursor_col = 0;
    console_update_cursor();
}

void console_set_color(uint8_t color) {
    text_color = color;
}

static void console_advance(void) {
    if (++cursor_col >= CONSOLE_WIDTH) {
        cursor_col = 0;
        if (++cursor_row >= CONSOLE_HEIGHT)
            console_scroll();
    }
}

void console_putc(char c) {
    if (c == '\n') {
        cursor_col = 0;
        if (++cursor_row >= CONSOLE_HEIGHT)
            console_scroll();
        console_update_cursor();
        return;
    }
    if (c == '\r') {
        cursor_col = 0;
        console_update_cursor();
        return;
    }
    if (c == '\t') {
        do {
            console_putc(' ');
        } while (cursor_col % 4 != 0);
        return;
    }
    if (c == '\b') {
        console_backspace();
        return;
    }
    if ((unsigned char)c < 0x20)
        return;

    VGA_MEMORY[cursor_row * CONSOLE_WIDTH + cursor_col] =
        ((uint16_t)text_color << 8) | (uint8_t)c;
    console_advance();
    console_update_cursor();
}

void console_backspace(void) {
    if (cursor_col > 0) {
        --cursor_col;
    } else if (cursor_row > 0) {
        --cursor_row;
        cursor_col = CONSOLE_WIDTH - 1;
    } else {
        return;
    }
    VGA_MEMORY[cursor_row * CONSOLE_WIDTH + cursor_col] =
        ((uint16_t)text_color << 8) | ' ';
    console_update_cursor();
}

void console_write(const char *s) {
    const char *p = s;
    while (*p)
        console_putc(*p++);
    /* Mirror console text to COM1 for headless/VM log capture. */
    serial_write(s);
}

void console_write_dec(uint32_t value) {
    char digits[11];
    size_t n = 0;
    do {
        digits[n++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value != 0);
    digits[n] = '\0';
    for (size_t i = 0; i < n / 2; ++i) {
        char tmp = digits[i];
        digits[i] = digits[n - 1 - i];
        digits[n - 1 - i] = tmp;
    }
    console_write(digits);
}
