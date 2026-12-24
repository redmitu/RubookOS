# RubookOS

**RubookOS is an original operating system developed from scratch.** It does not use Linux, BSD, or any other existing OS kernel as its runtime base. Every component in this repository is written specifically for RubookOS.

Current release: **RubookOS 0.1.0 — kernel basics** (32-bit i386 foundation, preparing for x86_64).

## What actually works today

- GRUB 2 Multiboot2 boot from a bootable ISO (VMware Workstation / Player and QEMU)
- Freestanding C kernel with a small assembly entry point
- Custom flat 4 GiB GDT loaded before entering C
- 256-entry IDT with CPU exception handlers (name, vector, error code, EIP)
- Remapped legacy PIC (IRQs 0x20..0x2F), spurious-IRQ detection, EOI handling
- PIT timer at 100 Hz with tick counter
- PS/2 keyboard driver (scancode set 1, Shift/Ctrl/Alt/CapsLock, 256-byte input buffer)
- VGA text console with scrolling, tab/backspace/CR/LF handling and hardware cursor
- COM1 serial logging (115200 8N1), mirroring console text for headless capture
- Minimal built-in command shell: `help`, `version`, `uptime`, `echo`, `clear`, `reboot`, `shutdown`
- `shutdown` tries QEMU/Bochs/VirtualBox poweroff ports and otherwise halts safely (no reboot loop); `reboot` uses the keyboard controller reset pulse
- GitHub Actions CI builds the ISO and runs automated QEMU boot and shell tests

**Not implemented yet:** x86_64 long mode, physical/virtual memory management, kernel heap, processes/threads, syscalls, userspace, storage/filesystems, graphics/framebuffer, window manager, networking, and browser. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Build dependencies (Debian/Ubuntu build host)

```sh
sudo apt update
sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools
```

Optional, for automated tests: `sudo apt install qemu-system-x86`.

Builds are automated in GitHub Actions (`.github/workflows/build.yml`), which also publishes the ISO as a downloadable artifact. To verify locally:

```sh
make check
make clean
make iso
make test
```

Output: `build/rubookos-0.1.0.iso`.

## VMware instructions

Create a new VM with:
- Guest OS: **Other Linux 3.x kernel 32-bit** (or generic 32-bit guest)
- 1 CPU, 512 MB RAM (128 MB minimum)
- BIOS firmware (UEFI is not supported yet)
- IDE/SATA virtual CD/DVD attached to `build/rubookos-0.1.0.iso`
- Optional 8 GB virtual disk (not used yet)
- NAT networking (not used yet)

From the `rubook:/$` prompt, type `help` for commands. `shutdown` powers off QEMU/Bochs/VirtualBox guests; on VMware, which has no ISA poweroff port yet, it prints a safe-to-power-off message and halts the CPU instead of rebooting. ACPI S5 shutdown is planned with ACPI support.

## Run and test in QEMU

```sh
make run    # interactive boot, serial on stdio
make test   # automated boot + keyboard/shell/shutdown tests
```

`make test` runs `scripts/test-boot.sh` (checks clean boot with no triple fault or exception) and `scripts/test-shell.py` (sends keystrokes via the QEMU monitor and verifies shell output and shutdown).

## Repository layout

```text
boot/grub/grub.cfg            GRUB boot menu
include/                      kernel headers
kernel/arch/i386/boot.S       Multiboot2 entry, early GDT load, stack
kernel/arch/i386/gdt_asm.S    GDT descriptors and lgdt/far jump
kernel/arch/i386/gdt.c        GDT init
kernel/arch/i386/idt_asm.S    IDT stubs for exceptions/IRQs, halt/reboot primitives
kernel/arch/i386/idt.c        IDT gate setup
kernel/arch/i386/interrupts.c exception and IRQ dispatch
kernel/arch/i386/power.c      shutdown and reboot
kernel/drivers/console.c      VGA text console
kernel/drivers/serial.c       COM1 serial driver
kernel/drivers/pic.c          8259A PIC remap and IRQ control
kernel/drivers/pit.c          PIT timer
kernel/drivers/keyboard.c     PS/2 keyboard
kernel/lib/string.c           freestanding string/memory helpers
kernel/shell.c                minimal built-in command shell
kernel/kernel.c               kernel initialization and idle loop
linker.ld                     kernel memory layout
Makefile                      build, check, run, test, clean
scripts/build-iso.sh          clean ISO build
scripts/test-boot.sh          headless boot smoke test
scripts/test-shell.py         interactive keyboard/shell test
.github/workflows/build.yml   CI build + QEMU tests
docs/ROADMAP.md               milestone roadmap and visual identity rules
```

## Visual identity and asset rules

RubookOS's identity is inspired by **Ruby and Book from Battle for Dream Island (BFDI)**, with a Windows 11 Fluent-inspired desktop aesthetic and custom RubookOS branding. Wallpapers featuring Ruby, Book, and both characters together are planned for the graphical desktop milestone.

Artwork must be original or properly licensed. Pinterest and similar sites may be used for visual inspiration only, **not** as permission to redistribute images. No third-party character art or wallpapers are bundled yet; see [docs/ROADMAP.md](docs/ROADMAP.md).
