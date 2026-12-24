#include "kernel.h"
#include "drivers/console.h"
#include "drivers/keyboard.h"
#include "drivers/pcspkr.h"
#include "drivers/pit.h"
#include "drivers/serial.h"
#include "arch/x86_64/cpu.h"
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

static bool parse_uint(const char *s, uint32_t *out) {
    if (!s || !*s)
        return false;
    uint32_t value = 0;
    while (*s >= '0' && *s <= '9') {
        if (value > 10000000u)
            return false;
        value = value * 10u + (uint32_t)(*s++ - '0');
    }
    if (*s != '\0')
        return false;
    *out = value;
    return true;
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
        console_write("  beep      play a short PC speaker alert\n");
        console_write("  tone      play a tone: tone <hz> <ms>\n");
        console_write("  about     show system information\n");
        console_write("  install   install RubookOS (Live CD installer)\n");
        console_write("  reboot    restart the machine\n");
        console_write("  shutdown  power off the machine\n");
    } else if (strcmp(cmd, "version") == 0) {
        console_write("RubookOS 0.2.0 (x86_64, long mode, custom kernel, GRUB Multiboot2, pcspkr)\n");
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
    } else if (strcmp(cmd, "about") == 0) {
        console_write("RubookOS 0.2.0 (x86_64 long mode, Live CD)\n");
        console_write("Kernel: custom from-scratch (no Linux/BSD)\n");
        console_write("Boot:   GRUB Multiboot2 -> long mode\n");
        console_write("CPU:    x86_64 (higher-half kernel)\n");
        console_write("Drivers: VGA text, COM1 serial, PIC, PIT, PS/2, PC speaker\n");
        console_write("License: GPL-3.0 (free software)\n");
    } else if (strcmp(cmd, "install") == 0) {
        console_write("RubookOS Live CD installer (0.2.0)\n");
        console_write("----------------------------------\n");
        console_write("This ISO is a bootable live environment.\n");
        console_write("Persistent disk install is not implemented yet (no disk/FS driver).\n\n");
        console_write("To try RubookOS now:\n");
        console_write("  - Boot this ISO in QEMU/VMware/VirtualBox (see wiki Setup)\n\n");
        console_write("To write the live ISO to a USB (on Linux/macOS):\n");
        console_write("  sudo dd if=rubookos-0.2.0.iso of=/dev/sdX bs=4M status=progress\n");
        console_write("  (replace /dev/sdX with your USB device)\n\n");
        console_write("Roadmap: disk driver + filesystem + real installer in a future milestone.\n");
    } else if (strcmp(cmd, "beep") == 0) {
        pcspkr_beep();
    } else if (strcmp(cmd, "tone") == 0) {
        char *arg2 = arg;
        while (*arg2 && *arg2 != ' ' && *arg2 != '\t')
            ++arg2;
        if (*arg2)
            *arg2++ = '\0';
        while (*arg2 == ' ' || *arg2 == '\t')
            ++arg2;
        uint32_t hz = 0, ms = 0;
        if (!parse_uint(arg, &hz) || !parse_uint(arg2, &ms) ||
            hz < 20 || hz > 20000 || ms == 0 || ms > 2000) {
            console_write("usage: tone <20..20000 hz> <1..2000 ms>\n");
            pcspkr_tone(180, 100);
        } else {
            pcspkr_tone(hz, ms);
        }
    } else if (strcmp(cmd, "reboot") == 0) {
        pcspkr_tone(660, 120);
        console_write("Rebooting RubookOS...\n");
        serial_write("Reboot requested.\n");
        system_reboot();
        console_write("Reboot failed; system halted.\n");
        cpu_halt_forever();
    } else if (strcmp(cmd, "shutdown") == 0) {
        pcspkr_tone(440, 80);
        pcspkr_tone(220, 140);
        console_write("Shutting down RubookOS...\n");
        serial_write("Shutdown requested.\n");
        system_shutdown();
    } else if (line_len > 0) {
        pcspkr_tone(180, 140); /* low error alert */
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
