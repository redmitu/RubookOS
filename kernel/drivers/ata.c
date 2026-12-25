#include "drivers/ata.h"
#include "arch/x86_64/cpu.h"

static int disk_present = -1; /* -1 = not probed yet */

static uint8_t ata_status(void) {
    return inb(ATA_PORT_STATUS);
}

/* Control port wait (4 reads) used after drive selection / commands. */
static void ata_io_wait_ctrl(void) {
    for (int i = 0; i < 4; ++i)
        (void)inb(0x3F6);
}

/* Select the master drive for the given LBA (0xE0 | high LBA bits). */
static void ata_select(uint64_t lba) {
    outb(ATA_PORT_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    ata_io_wait_ctrl();
}

/* Probe: select master, zero sector count/LBA, send IDENTIFY. */
int ata_disk_present(void) {
    if (disk_present >= 0)
        return disk_present;

    outb(ATA_PORT_DRIVE, 0xE0);
    outb(ATA_PORT_SECCOUNT, 0x00);
    outb(ATA_PORT_LBA0, 0x00);
    outb(ATA_PORT_LBA1, 0x00);
    outb(ATA_PORT_LBA2, 0x00);
    outb(ATA_PORT_STATUS, ATA_CMD_IDENTIFY);

    uint8_t st = 0xFF;
    for (int i = 0; i < 10000; ++i) {
        st = ata_status();
        if (!(st & ATA_ST_BSY))
            break;
    }
    /* Without a drive the status reads 0xFF (unconfigured). */
    disk_present = !((st & (ATA_ST_ERR | ATA_ST_DF)) || st == 0xFF);
    return disk_present;
}

/* Wait for BSY=0. Returns 0 on success, -1 on timeout/error. */
static int ata_wait_not_busy(void) {
    for (int i = 0; i < 100000; ++i) {
        uint8_t st = ata_status();
        if ((st & ATA_ST_BSY) == 0)
            return 0;
        if ((st & (ATA_ST_ERR | ATA_ST_DF)))
            return -1;
    }
    return -1;
}

/* Wait for DRQ=1 and BSY=0 (data ready). Returns 1 on success. */
static int ata_wait_drq(void) {
    for (int i = 0; i < 100000; ++i) {
        uint8_t st = ata_status();
        if ((st & ATA_ST_BSY) == 0 && (st & ATA_ST_DRQ))
            return 1;
        if ((st & (ATA_ST_ERR | ATA_ST_DF)))
            return -1;
    }
    return -1;
}

int ata_read_sector(uint64_t lba, uint8_t *buf) {
    if (ata_wait_not_busy() != 0)
        return -1;
    ata_select(lba);
    outb(ATA_PORT_SECCOUNT, 1);
    outb(ATA_PORT_LBA0, (uint8_t)(lba & 0xFF));
    outb(ATA_PORT_LBA1, (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_PORT_LBA2, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_PORT_STATUS, ATA_CMD_READ);

    if (ata_wait_drq() != 1)
        return -1;

    for (uint32_t w = 0; w < 256; ++w) {
        uint16_t v = inw(ATA_PORT_DATA);
        buf[2 * w] = (uint8_t)(v & 0xFF);
        buf[2 * w + 1] = (uint8_t)(v >> 8);
    }
    /* Acknowledge: one status read clears DRQ. */
    (void)ata_status();
    return 0;
}

int ata_write_sector(uint64_t lba, const uint8_t *buf) {
    if (ata_wait_not_busy() != 0)
        return -1;
    ata_select(lba);
    outb(ATA_PORT_SECCOUNT, 1);
    outb(ATA_PORT_LBA0, (uint8_t)(lba & 0xFF));
    outb(ATA_PORT_LBA1, (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_PORT_LBA2, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_PORT_STATUS, ATA_CMD_WRITE);

    /* Let the command complete, then wait for the drive to be ready
       (!BSY && DRQ) before receiving data. */
    ata_io_wait_ctrl();
    if (ata_wait_drq() != 1)
        return -1;

    for (uint32_t w = 0; w < 256; ++w) {
        uint16_t v = (uint16_t)buf[2 * w] | ((uint16_t)buf[2 * w + 1] << 8);
        outw(ATA_PORT_DATA, v);
    }
    /* Acknowledge: one status read clears DRQ. */
    (void)ata_status();
    return 0;
}
