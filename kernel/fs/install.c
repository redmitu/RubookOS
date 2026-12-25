#include "fs/fs.h"
#include "fs/fat.h"
#include "drivers/ata.h"
#include "drivers/console.h"

/* The kernel image (the linked ELF) is embedded in the .payload section.
   These are weak so the intermediate link (before payload.o exists)
   still succeeds; the final kernel links payload.o. */
extern const uint8_t payload_begin[] __attribute__((weak));
extern const uint8_t payload_end[] __attribute__((weak));

int fs_install(void) {
    if (!ata_disk_present()) {
        console_write("No ATA disk found. Attach a master IDE drive and retry.\n");
        return -1;
    }

    /* Let the drive settle after the presence probe. */
    for (uint32_t i = 0; i < 2000000u; ++i)
        ;

    fat_volume_t vol;
    if (fat_format(&vol) != 0) {
        console_write("Failed to format the disk as FAT12.\n");
        return -1;
    }

    uint32_t size = (uint32_t)(payload_end - payload_begin);
    if (fat_write_file(&vol, "kernel.elf", payload_begin, size) != 0) {
        console_write("Failed to write kernel.elf to the filesystem.\n");
        return -1;
    }

    console_write("Install complete: kernel.elf (");
    console_write_dec(size);
    console_write(" bytes) written to the FAT12 volume on the disk.\n");
    return 0;
}
