<div align="center">

![RubookOS banner](assets/banner.png)

# RubookOS

**An original operating system built from scratch — no Linux, BSD, or other OS kernel underneath.**

[![Build and boot test](https://github.com/redmitu/RubookOS/actions/workflows/build.yml/badge.svg)](https://github.com/redmitu/RubookOS/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.3.0-EE2D5F?style=flat-square)](https://github.com/redmitu/RubookOS/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue?style=flat-square)](LICENSE)
[![Architecture](https://img.shields.io/badge/arch-x86__64-6C4DF6?style=flat-square)](https://github.com/redmitu/RubookOS/wiki/Roadmap)
[![Docs: Wiki](https://img.shields.io/badge/docs-Wiki-57FF57?style=flat-square&logo=github)](https://github.com/redmitu/RubookOS/wiki)

</div>

## Overview

RubookOS is a hobby operating system written from the ground up in C and x86 assembly, booted by GRUB 2. The visual identity is inspired by **Ruby and Book (BFDI)** with a Windows 11 Fluent-inspired desktop direction and an original **ruby diamond on a CRT monitor** emblem.

> **All documentation lives in the [RubookOS Wiki](https://github.com/redmitu/RubookOS/wiki)** — setup, commands, architecture, roadmap, visual identity, FAQ, and guides on making the repo shine.

Current release: **0.3.0 — x86_64 long-mode kernel + Live CD shell + ATA/FAT12 disk install** (from-scratch, no Linux/BSD).

## What actually works today

- **x86_64 long mode**: GRUB Multiboot2 -> 32-bit bootstrap -> PAE paging (identity + higher-half) -> 64-bit GDT/IDT/kernel
- GRUB 2 Multiboot2 bootable Live CD ISO (QEMU/VMware/real BIOS hardware)
- Freestanding C kernel (higher-half, `-mcmodel=kernel`, no red zone/SSE) + x86_64 assembly entry
- 256-entry IDT with CPU exception reporting (name, vector, error code, RIP)
- Remapped 8259A PIC (IRQs `0x20..0x2F`), spurious-IRQ detection, EOI, per-driver IRQ masks
- PIT 100 Hz timer, PS/2 keyboard (scancode set 1, Shift/Ctrl/Alt/CapsLock), scrolling VGA text console
- COM1 serial logging (115200 8N1) mirroring console text for headless capture
- **PC speaker (`pcspkr`)** on PIT channel 2: 3-note boot chime, error/alert tones, `beep` and `tone <hz> <ms>`
- Built-in shell: `help`, `version`, `uptime`, `echo`, `clear`, `beep`, `tone`, `about`, `install`, `reboot`, `shutdown`
- ATA block layer (primary master, PIO sector read/write) + FAT12 filesystem (format, file write) on an attached IDE disk
- `install` command: with an IDE disk attached, formats it as FAT12 and writes the kernel image (payload) as `kernel.elf`; on a machine without a disk it explains that the Live CD must be used
- `shutdown` powers off QEMU/Bochs/VirtualBox guests; on VMware/physical hardware it halts safely
- GitHub Actions CI builds the ISO and runs automated QEMU boot + keyboard/shell/shutdown tests

**Not implemented yet:** partition-based install, persistent disk installer via the ISO path, physical/virtual memory manager (beyond boot paging), kernel heap, processes/threads, syscalls, userspace, filesystem read support for userspace, framebuffer GUI/window manager, native app system, networking, and browser. See the [Wiki Roadmap](https://github.com/redmitu/RubookOS/wiki/Roadmap).

## Screenshots

Authentic QEMU VGA captures from `scripts/capture-screenshots.py` (0.1.5):

| Boot & driver init | Shell session | PC speaker tones |
| --- | --- | --- |
| ![Boot screen](assets/screenshots/boot.png) | ![Shell session](assets/screenshots/shell.png) | ![Tone commands](assets/screenshots/tones.png) |

## Quick start

Download the `rubookos-iso` artifact from the latest green [GitHub Actions run](https://github.com/redmitu/RubookOS/actions), or build it yourself:

```sh
git clone https://github.com/redmitu/RubookOS.git
cd RubookOS
make check
make iso
make test
qemu-system-i386 -m 512M -cdrom build/rubookos-0.3.0.iso -display gtk
```

For **Windows, macOS, and Linux** VM setup (VMware, QEMU, Hyper-V, VirtualBox, virt-manager, Bochs), see **[Wiki → Setup](https://github.com/redmitu/RubookOS/wiki/Setup)** (also linked from [SETUP.md](SETUP.md)).

Build dependencies on Debian/Ubuntu: `sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools qemu-system-x86`.

## Documentation hub (Wiki)

| Page | What you'll find |
| --- | --- |
| [Home](https://github.com/redmitu/RubookOS/wiki) | Wiki index and quick start |
| [Setup](https://github.com/redmitu/RubookOS/wiki/Setup) | Windows / macOS / Linux via VMware, QEMU, Hyper-V, VirtualBox, others |
| [Commands](https://github.com/redmitu/RubookOS/wiki/Commands) | Shell commands and PC speaker alert tones |
| [Architecture](https://github.com/redmitu/RubookOS/wiki/Architecture) | Boot flow, GDT/IDT, drivers, memory layout |
| [Roadmap](https://github.com/redmitu/RubookOS/wiki/Roadmap) | Milestones from 0.1.5 to x86_64, userspace, desktop, networking |
| [Development](https://github.com/redmitu/RubookOS/wiki/Development) | Toolchain, make targets, CI, wiki editing |
| [Visual Identity](https://github.com/redmitu/RubookOS/wiki/Visual-Identity) | Ruby & Book theme, CRT ruby logo, Fluent-inspired direction |
| [Art & Licenses](https://github.com/redmitu/RubookOS/wiki/Art-Licenses) | Original/properly licensed artwork rules |
| [GitHub Guide](https://github.com/redmitu/RubookOS/wiki/GitHub-Guide) | How to make the repo cool: checklist, settings, what to add |
| [Contributing](https://github.com/redmitu/RubookOS/wiki/Contributing) | Component publish policy and ground rules |
| [Security](https://github.com/redmitu/RubookOS/wiki/Security) | Supported versions and private vulnerability reporting |
| [Changelog](https://github.com/redmitu/RubookOS/wiki/Changelog) · [FAQ](https://github.com/redmitu/RubookOS/wiki/FAQ) | Version history and answers |

## Repository layout

```text
assets/                       original logo, banners, and authentic QEMU screenshots
boot/grub/grub.cfg            GRUB boot menu
include/                      kernel headers (arch/i386, drivers, lib, core)
kernel/arch/i386/             boot.S, GDT, IDT, interrupt dispatch, power control
kernel/drivers/               console, serial, PIC, PIT, pcspkr, PS/2 keyboard
kernel/lib/string.c           freestanding string/memory helpers
kernel/shell.c                minimal built-in command shell
kernel/kernel.c               kernel initialization and idle loop
linker.ld                     kernel memory layout
Makefile                      check, kernel, iso, run, test, clean
scripts/generate-art.py       regenerates original logo and banners
scripts/capture-screenshots.py regenerates QEMU VGA screenshots
scripts/test-boot.sh          headless boot smoke test
scripts/test-shell.py         interactive keyboard/shell/shutdown test
.github/workflows/            CI build/test and release workflows
.github/ISSUE_TEMPLATE/       bug report and feature request templates
SETUP.md / SECURITY.md / CONTRIBUTING.md / CODE_OF_CONDUCT.md   GitHub health files
```

## Visual identity & artwork rules

The Ruby & Book (BFDI) theme and Windows 11 Fluent-inspired desktop direction use **original or properly licensed artwork only**. Pinterest and similar sites are for inspiration, **not** redistribution permission; no unlicensed third-party character art or Microsoft assets are bundled. See [Wiki → Art & Licenses](https://github.com/redmitu/RubookOS/wiki/Art-Licenses) and `assets/LICENSES.md`.

## License

Source code: [GNU General Public License v3.0](LICENSE). Artwork rules: [Wiki → Art & Licenses](https://github.com/redmitu/RubookOS/wiki/Art-Licenses).
