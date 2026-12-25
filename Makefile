CC      := gcc
LD      := ld
AS      := gcc
CFLAGS  := -m64 -std=gnu11 -ffreestanding -fno-pie -fno-pic -mcmodel=kernel \
           -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -fno-stack-protector \
           -fno-builtin -Wall -Wextra -Werror -O2 -Iinclude -MMD -MP
ASFLAGS := -m64 -ffreestanding -fno-pie -fno-pic
LDFLAGS := -m elf_x86_64 -T linker.ld -nostdlib

VERSION := 0.5.0
BUILD   := build
ISO_ROOT := $(BUILD)/iso
KERNEL  := $(BUILD)/rubookos.elf
ISO     := $(BUILD)/rubookos-$(VERSION).iso

GRUB_MKRESCUE := $(shell command -v grub-mkrescue 2>/dev/null || \
                        command -v grub2-mkrescue 2>/dev/null)

SOURCES_S := $(sort $(wildcard kernel/arch/x86_64/*.S))
SOURCES_C := $(sort $(wildcard kernel/*.c kernel/arch/x86_64/*.c \
                              kernel/drivers/*.c kernel/lib/*.c kernel/fs/*.c))
OBJECTS   := $(patsubst kernel/%.S,$(BUILD)/%.o,$(SOURCES_S)) \
             $(patsubst kernel/%.c,$(BUILD)/%.o,$(SOURCES_C))

.PHONY: all kernel iso check run test print-iso clean

all: iso

check:
	@command -v $(CC) >/dev/null || (echo "Missing gcc"; exit 1)
	@command -v $(LD) >/dev/null || (echo "Missing ld"; exit 1)
	@printf 'int f(void){return 0;}\n' | $(CC) -m64 -x c -c - -o /dev/null \
		|| (echo "gcc lacks 64-bit support"; exit 1)
	@test -n "$(GRUB_MKRESCUE)" \
		|| (echo "Missing grub-mkrescue/grub2-mkrescue. Install grub-pc-bin grub-common xorriso mtools."; exit 1)
	@echo "Build toolchain OK (x86_64, $(GRUB_MKRESCUE))."

$(BUILD)/%.o: kernel/%.S
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD)/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

kernel: $(KERNEL)

$(KERNEL): $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)
	@printf '%b\n' \
		'\t.section .payload,"a"' \
		'\t.global payload_begin' \
		'payload_begin:' \
		'\t.incbin "$(KERNEL)"' \
		'\t.global payload_end' \
		'payload_end:' > $(BUILD)/payload.S
	$(AS) $(ASFLAGS) -c $(BUILD)/payload.S -o $(BUILD)/payload.o
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS) $(BUILD)/payload.o
	@echo "Built $(KERNEL)"

iso: $(KERNEL) boot/grub/grub.cfg
	@test -n "$(GRUB_MKRESCUE)" \
		|| (echo "Missing grub-mkrescue/grub2-mkrescue. Install grub-pc-bin grub-common xorriso mtools."; exit 1)
	@mkdir -p $(ISO_ROOT)/boot/grub
	cp $(KERNEL) $(ISO_ROOT)/boot/rubookos.elf
	cp boot/grub/grub.cfg $(ISO_ROOT)/boot/grub/grub.cfg
	$(GRUB_MKRESCUE) -o $(ISO) $(ISO_ROOT)
	@echo "ISO ready: $(ISO)"

print-iso:
	@printf '%s\n' '$(ISO)'

run: iso
	@command -v qemu-system-x86_64 >/dev/null || (echo "Install qemu-system-x86."; exit 1)
	qemu-system-x86_64 -m 512M -cdrom $(ISO) -serial stdio -no-reboot

test: iso
	./scripts/test-boot.sh $(ISO)
	./scripts/test-shell.py $(ISO)
	./scripts/test-install.py $(ISO)

-include $(OBJECTS:.o=.d)

clean:
	@mkdir -p $(BUILD)
	@find $(BUILD) -mindepth 1 -maxdepth 1 ! -name '.gitignore' -exec rm -rf {} +
