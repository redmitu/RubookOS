# Setup

**All RubookOS setup documentation has moved to the [RubookOS Wiki → Setup](https://github.com/redmitu/RubookOS/wiki/Setup).**

The wiki Setup guide covers:

- Windows: VMware Workstation Player/Pro, QEMU, Hyper-V (including the 32-bit guest limitation and nested-QEMU workaround), VirtualBox, Bochs/PCem
- macOS: QEMU (Homebrew), VMware Fusion (Intel vs Apple Silicon), UTM, Parallels
- Linux: QEMU, VMware Workstation Player, virt-manager/libvirt, Bochs
- ISO download, BIOS/32-bit guest requirements, keyboard/audio notes, and troubleshooting

Quick start:

```sh
make check && make iso && make test
qemu-system-i386 -m 512M -cdrom build/rubookos-0.1.5.iso -display gtk
```

See also [Wiki Home](https://github.com/redmitu/RubookOS/wiki), [Wiki Commands](https://github.com/redmitu/RubookOS/wiki/Commands), and [Wiki FAQ](https://github.com/redmitu/RubookOS/wiki/FAQ).
