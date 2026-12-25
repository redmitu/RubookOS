#ifndef RUBOOK_DRIVERS_ATA_H
#define RUBOOK_DRIVERS_ATA_H

#include <stdint.h>

/* ATA (PATA) primary bus I/O ports (as exposed by QEMU's piix/IDE). */
#define ATA_PORT_DATA     0x1F0
#define ATA_PORT_SECCOUNT 0x1F2
#define ATA_PORT_LBA0     0x1F3
#define ATA_PORT_LBA1     0x1F4
#define ATA_PORT_LBA2     0x1F5
#define ATA_PORT_DRIVE    0x1F6
#define ATA_PORT_STATUS   0x1F7

#define ATA_CMD_READ      0x20
#define ATA_CMD_WRITE     0x30
#define ATA_CMD_IDENTIFY  0xEC

#define ATA_ST_ERR 0x01
#define ATA_ST_DF  0x20
#define ATA_ST_BSY 0x80
#define ATA_ST_DRQ 0x08

/* Probe for a master ATA drive. Caches the result. */
int ata_disk_present(void);

/* Read one sector (512 bytes assumed by callers) at LBA. Returns 0 on success. */
int ata_read_sector(uint64_t lba, uint8_t *buf);

/* Write one sector at LBA. Returns 0 on success. */
int ata_write_sector(uint64_t lba, const uint8_t *buf);

#endif
