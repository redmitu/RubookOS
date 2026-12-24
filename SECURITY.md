# Security Policy

> Full policy and disclosure details: [RubookOS Wiki → Security](https://github.com/redmitu/RubookOS/wiki/Security)

## Supported versions

| Version | Supported |
| --- | --- |
| 0.1.5 | ✅ Current release |
| 0.1.0 and earlier | ❌ |

## Reporting a vulnerability

Use **GitHub's Security tab → Report a vulnerability** (private vulnerability reporting / Security Advisory). If that is unavailable, contact `@redmitu` privately on GitHub. **Do not open a public issue for an unpatched vulnerability.**

Include the affected version/commit, component, reproduction steps (QEMU command or serial log), and impact. We aim to acknowledge within 7 days, assess within 14 days, and publish a coordinated fix/advisory after testing.

## Scope & notes

In scope: kernel memory/exception/interrupt bugs, drivers (PIC, PIT, PS/2, PC speaker, VGA, COM1), boot/linker/ISO build scripts, and future userspace/syscall/filesystem/networking code. Out of scope: host OS, hypervisor, upstream GRUB/toolchain bugs, and missing mitigations planned for later milestones.

RubookOS 0.1.5 is a single-ring experimental kernel without userspace isolation or virtual memory — run it only inside a virtual machine. See [Wiki Setup](https://github.com/redmitu/RubookOS/wiki/Setup).
