#include "drivers/keyboard.h"
#include "drivers/pic.h"
#include "arch/x86_64/cpu.h"

#define KB_CMD    0x64
#define KB_DATA   0x60
#define KB_STATUS 0x64

#define BUFFER_SIZE 256
#define BUFFER_MASK (BUFFER_SIZE - 1)

static volatile char buffer[BUFFER_SIZE];
static volatile uint32_t buf_head = 0;
static volatile uint32_t buf_tail = 0;

static bool left_shift = false;
static bool right_shift = false;
static bool left_ctrl = false;
static bool right_ctrl = false;
static bool left_alt = false;
static bool caps_lock = false;
static bool extended = false;

/* US layout, PS/2 scancode set 1, unshifted / shifted ASCII. */
static const char plain_map[128] = {
    [0x01] = 0x1B,
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
    [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
    [0x0C] = '-', [0x0D] = '=', [0x0E] = '\b', [0x0F] = '\t',
    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
    [0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
    [0x1A] = '[', [0x1B] = ']', [0x1C] = '\n',
    [0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
    [0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l',
    [0x27] = ';', [0x28] = '\'', [0x29] = '`',
    [0x2B] = '\\',
    [0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
    [0x31] = 'n', [0x32] = 'm',
    [0x33] = ',', [0x34] = '.', [0x35] = '/',
    [0x39] = ' ',
};

static const char shift_map[128] = {
    [0x01] = 0x1B,
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
    [0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
    [0x0C] = '_', [0x0D] = '+', [0x0E] = '\b', [0x0F] = '\t',
    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
    [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
    [0x1A] = '{', [0x1B] = '}', [0x1C] = '\n',
    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
    [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
    [0x27] = ':', [0x28] = '"', [0x29] = '~',
    [0x2B] = '|',
    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
    [0x31] = 'N', [0x32] = 'M',
    [0x33] = '<', [0x34] = '>', [0x35] = '?',
    [0x39] = ' ',
};

static void buffer_push(char c) {
    uint32_t next = (buf_head + 1) & BUFFER_MASK;
    if (next == buf_tail)
        return; /* buffer full: drop character rather than corrupt state */
    buffer[buf_head] = c;
    buf_head = next;
}

static void keyboard_wait_input_clear(void) {
    for (uint32_t i = 0; i < 10000; ++i)
        if (!(inb(KB_STATUS) & 0x02))
            return;
}

static void keyboard_wait_output_clear(void) {
    for (uint32_t i = 0; i < 10000; ++i)
        if (!(inb(KB_STATUS) & 0x01))
            return;
}

void keyboard_init(void) {
    /* Drain stale bytes left by firmware/GRUB. */
    for (uint32_t i = 0; i < 256; ++i) {
        if (!(inb(KB_STATUS) & 0x01))
            break;
        (void)inb(KB_DATA);
    }

    keyboard_wait_input_clear();
    outb(KB_CMD, 0x20); /* read controller configuration byte */
    keyboard_wait_output_clear();
    uint8_t config = inb(KB_DATA);

    /* Enable port 1 interrupt, clear port 2 interrupt and port 1 disable. */
    uint8_t new_config = (uint8_t)((config | 0x01) & ~0x12);
    keyboard_wait_input_clear();
    outb(KB_CMD, 0x60); /* write controller configuration byte */
    keyboard_wait_input_clear();
    outb(KB_DATA, new_config);

    /* Controller command 0xAE enables the keyboard interface. */
    keyboard_wait_input_clear();
    outb(KB_CMD, 0xAE);
    keyboard_wait_output_clear();
    (void)inb(KB_DATA); /* consume ACK (0xFA) */

    /* Device command 0xF4 goes to port 0x60 (NOT 0x64: 0xF4 on the command
       port is the 8042 "pulse output bit 0" CPU reset command!). */
    keyboard_wait_input_clear();
    outb(KB_DATA, 0xF4); /* enable keyboard scanning */
    keyboard_wait_output_clear();
    (void)inb(KB_DATA); /* consume ACK (0xFA) */

    pic_unmask(1); /* IRQ1 -> vector 33 */
}

void keyboard_reset_buffer(void) {
    buf_head = 0;
    buf_tail = 0;
    extended = false;
}

void keyboard_irq(void) {
    if (!(inb(KB_STATUS) & 0x01))
        return; /* spurious IRQ1 */

    uint8_t scancode = inb(KB_DATA);
    bool release = (scancode & 0x80) != 0;
    uint8_t code = (uint8_t)(scancode & 0x7F);

    if (code == 0xE0) {
        extended = !release;
        return;
    }
    if (code == 0xE1) {
        extended = false;
        return; /* Pause/Break sequence */
    }

    if (!release && extended) {
        switch (code) {
        case 0x1D: right_ctrl = true;  extended = false; return;
        case 0x38: /* right Alt */
        case 0x2A: /* right Shift */   extended = false; return;
        default:   extended = false; return; /* arrows/nav keys ignored for now */
        }
    }
    extended = false;

    switch (code) {
    case 0x2A: left_shift  = !release; return;
    case 0x36: right_shift = !release; return;
    case 0x1D: left_ctrl   = !release; return;
    case 0x38: left_alt    = !release; return;
    case 0x3A:
        if (!release) caps_lock = !caps_lock;
        return;
    default:
        break;
    }

    if (release || code >= 128)
        return;

    char c = plain_map[code];
    bool shift = left_shift || right_shift;
    if (shift)
        c = shift_map[code];
    else if (caps_lock && c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');

    if (left_ctrl || right_ctrl) {
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 1);
        else if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 1);
        else
            return;
    }
    if (left_alt)
        return;

    if (c)
        buffer_push(c);
}

bool keyboard_getchar(char *out) {
    if (buf_tail == buf_head)
        return false;
    *out = buffer[buf_tail];
    buf_tail = (buf_tail + 1) & BUFFER_MASK;
    return true;
}
