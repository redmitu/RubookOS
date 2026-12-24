#include "kernel.h"
#include "drivers/console.h"
#include "drivers/keyboard.h"
#include "drivers/pit.h"
#include "drivers/serial.h"
#include "arch/i386/cpu.h"
#include "lib/string.h"

#define LINE_MAX 128

static char line[LINE_MAX];
static size_t line_len = 0;

static void prompt(void) {
    console_set_color(0x0A); /* light green */
    console_write("rubook:/$ ");
    console_set_color(0x0F);
}

void shell_init(void) {
    keyboard_reset_buffer();
    line_len = 0;
    prompt();
}

static void run_command(char *cmd) {
    /* Split off the first whitespace-delimited argument. */
    char *arg = cmd;
    while (*arg && *arg != ' ' && *arg != '\t')
        ++arg;
    if (*arg)
        *arg++ = '\0';
    while (*arg == ' ' || *arg == '\t')
        ++arg;

    if (strcmp(cmd, "help") == 0) {
        console_write("Commands:\n");
        console_write("  help      show this list\n");
        console_write("  version   show kernel version\n");
        console_write("  uptime    show time since boot\n");
        console_write("  echo      print text\n");
        console_write("  clear     clear the screen\n");
        console_write("  reboot    restart the machine\n");
        console_write("  shutdown  power off the machine\n");
    } else if (strcmp(cmd, "version") == 0) {
        console_write("RubookOS 0.1.0 (i386, custom kernel, GRUB Multiboot2)\n");
    } else if (strcmp(cmd, "uptime") == 0) {
        uint32_t secs = pit_ticks() / 100u;
        console_write("uptime: ");
        console_write_dec(secs);
        console_write(" seconds (100 Hz PIT)\n");
    } else if (strcmp(cmd, "echo") == 0) {
        console_write(arg);
        console_write("\n");
    } else if (strcmp(cmd, "clear") == 0) {
        console_clear();
    } else if (strcmp(cmd, "reboot") == 0) {
        console_write("Rebooting RubookOS...\n");
        serial_write("Reboot requested.\n");
        system_reboot();
        console_write("Reboot failed; system halted.\n");
        cpu_halt_forever();
    } else if (strcmp(cmd, "shutdown") == 0) {
        console_write("Shutting down RubookOS...\n");
        serial_write("Shutdown requested.\n");
        system_shutdown();
    } else if (line_len > 0) {
        console_write("Unknown command: ");
        console_write(cmd);
        console_write(" (type 'help')\n");
    }
}

void shell_run(void) {
    char c;
    while (keyboard_getchar(&c)) {
        if (c == '\r' || c == '\n') {
            console_putc('\n');
            line[line_len] = '\0';
            if (line_len > 0) {
                serial_write("shell> ");
                serial_write(line);
                serial_write("\n");
                run_command(line);
            }
            line_len = 0;
            prompt();
            continue;
        }
        if (c == '\b') {
            if (line_len > 0) {
                --line_len;
                console_backspace();
            }
            continue;
        }
        if (c == 0x03) { /* Ctrl+C: cancel current line */
            console_putc('\n');
            line_len = 0;
            prompt();
            continue;
        }
        if ((unsigned char)c < 0x20)
            continue;
        if (line_len + 1 < LINE_MAX) {
            line[line_len++] = c;
            console_putc(c);
        }
    }
}
