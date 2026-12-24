# RubookOS roadmap

## Principles

- **Genuine from-scratch OS.** Every kernel component, driver, and userspace program is written for RubookOS. Linux, BSD, and other existing OS kernels are never used as a runtime base or substituted for unfinished features.
- **Incremental, testable milestones.** Each milestone leaves the ISO buildable in GitHub Actions and bootable in QEMU and VMware Workstation/Player. No big-bang rewrites that break booting.
- **Automated verification.** `.github/workflows/build.yml` runs `make check`, builds the ISO, and runs `make test` (boot smoke test + keyboard/shell/shutdown test). CI is the canonical build path; local builds are for verification only.
- **Honest status.** Document what works and what does not. Do not claim a feature exists because a stub or header is present.

## Current status: 0.1.0 — kernel boot foundation (i386)

Implemented:
- GRUB 2 Multiboot2 boot, freestanding C kernel + i386 assembly entry
- Flat 4 GiB GDT, 256-entry IDT with CPU exception reporting
- Remapped 8259A PIC, spurious-IRQ detection, EOI, per-driver IRQ masking
- PIT 100 Hz tick counter, PS/2 keyboard (scancode set 1), scrolling VGA text console, COM1 serial logging
- Minimal built-in shell (`help`, `version`, `uptime`, `echo`, `clear`, `reboot`, `shutdown`)
- Safe shutdown (QEMU/Bochs/VirtualBox ISA ports + safe halt fallback) and keyboard-controller reboot

Not implemented yet: x86_64 long mode, physical/virtual memory management, heap, processes/threads, syscalls, userspace, storage/drivers, filesystems, graphics, window manager, app system, networking, browser.

## Planned milestones

### 0.2.0 — x86_64 long mode
Switch the architecture foundation from i386 to 64-bit: PAE page tables, 64-bit GDT/IDT, long-mode entry, higher-half kernel layout, stack and calling convention, updated linker script and Multiboot2 boot path. Keep the console/serial/shell tests working throughout.

### 0.3.0 — Physical and virtual memory management
Parse the Multiboot2 memory map, build a physical frame allocator (bitmap), implement kernel paging (map kernel, MMIO, and heap regions), and add a kernel heap allocator with basic integrity checks. Add kernel shell commands to report free/used memory.

### 0.4.0 — Interrupts, scheduling, userspace, and syscalls
APIC/IOAPIC and HPET/APIC timer, per-CPU state, cooperative then preemptive scheduler, kernel threads, ring-3 privilege separation, ELF64 loader, syscall ABI (minimum: write, read, exit, yield, time, brk/mmap), and a small C runtime for userspace programs.

### 0.5.0 — Storage and filesystems
Basic block layer with ATA PIO and then AHCI SATA (plus VirtIO block for testing), partition parsing, and an original or properly licensed read/write filesystem (start with a simple FAT32 reader, then a RubookOS-native journaling filesystem). Expose files to userspace through the syscall layer and a virtual filesystem (VFS) abstraction.

### 0.6.0 — Graphics, desktop, and custom app system
VESA BIOS / graphical framebuffer boot, pixel drawing primitives, bitmap and vector fonts, window manager/compositor with a Windows 11-inspired Fluent aesthetic (rounded corners, acrylic-like blur where feasible, light/dark themes, centered taskbar, start menu), mouse input, and a native RubookOS app format and launcher.

Visual identity milestones:
- RubookOS wordmark, boot splash, and original Fluent-inspired icons with Ruby & Book (BFDI) theming
- Wallpapers featuring Ruby, Book, and Ruby + Book together, rendered as original artwork created for RubookOS
- Ruby/Book-themed system accents, sounds, and default app icons

### 0.7.0 — Networking
PCI device discovery, VirtIO-net and/or Intel e1000 driver, Ethernet, ARP, IPv4, ICMP, UDP, DHCP, and a basic TCP stack. Userspace socket syscalls and a simple configuration/app layer.

### Later — Chromium-based browser (only when the platform is mature)
A Chromium-derived browser requires a large userspace foundation: 64-bit virtual memory, multithreading, IPC, filesystem, networking/TLS, graphics/compositing, font rendering, and a porting layer for the host OS. It is a long-term goal, not a near-term feature. Any Chromium port must keep its own upstream license compliance (Chromium is BSD-licensed; third-party bundled components carry their own licenses and attributions) and must not be represented as an original RubookOS kernel component.

## Visual identity and asset licensing rules

RubookOS's mascot/visual theme is inspired by **Ruby and Book from Battle for Dream Island (BFDI)**, combined with a Windows 11 Fluent-inspired desktop look and original RubookOS branding.

- Ruby and Book are third-party characters owned by their respective creators; their likeness is not covered by this repository's GPL-3.0 license.
- Pinterest, art websites, and screenshots may be used for **style inspiration only**. They are **not** permission to copy, redistribute, or bundle images.
- Bundled artwork must be either:
  1. **Original art created for RubookOS** (preferred: original Ruby/Book-inspired illustrations, wallpapers, and icons), or
  2. **Properly licensed third-party assets** whose license permits redistribution, with source attribution and license text recorded in `assets/LICENSES.md`.
- Do not copy Microsoft Windows 11 icons, wallpapers, fonts, or trademarks. "Windows 11-inspired" refers to layout and design language, not asset reuse.
- Any generated or contributed art must be reviewed for licensing before inclusion in the ISO.
