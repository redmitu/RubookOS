#include "fs/fat.h"
#include "drivers/ata.h"
#include "arch/x86_64/cpu.h"
#include "lib/string.h"
#include "drivers/console.h"

#define SECTOR_SIZE 512

/* Layout used by fat_format(): 32768 total sectors, 1 sector/cluster,
   1 reserved sector, 2 FATs of 96 sectors, 512 root entries (32 sectors). */
#define FAT_BUF_SIZE (96 * SECTOR_SIZE)
#define ROOT_BUF_SIZE (512 * 32)

static uint8_t fat_buf[FAT_BUF_SIZE];
static uint8_t root_buf[ROOT_BUF_SIZE];
static uint8_t bpb_sector[SECTOR_SIZE];

typedef struct {
    char name[11];
    uint8_t attr;
    uint16_t first_cluster;
    uint32_t size;
} fat_dir_entry_t;

/* ---------- FAT12 entry access (fat_buf holds the whole FAT) ---------- */

static uint16_t fat_entry_get(const fat_volume_t *vol, uint32_t clus) {
    (void)vol;
    uint64_t off = clus + (clus >> 1);
    if (clus & 1)
        return (uint16_t)(fat_buf[off] | ((fat_buf[off + 1] & 0x0F) << 8));
    return (uint16_t)((fat_buf[off] << 4) | (fat_buf[off + 1] >> 4));
}

static void fat_entry_set(uint32_t clus, uint16_t v) {
    uint64_t off = clus + (clus >> 1);
    if (clus & 1) {
        fat_buf[off] = (uint8_t)(v & 0xFF);
        fat_buf[off + 1] = (uint8_t)((fat_buf[off + 1] & 0xF0) | ((v >> 8) & 0x0F));
    } else {
        fat_buf[off] = (uint8_t)((v >> 4) & 0xFF);
        fat_buf[off + 1] = (uint8_t)((fat_buf[off + 1] & 0x0F) | ((v & 0x0F) << 4));
    }
}

/* ---------- Volume geometry ---------- */

static int fat_compute_geometry(fat_volume_t *vol) {
    if (vol->bytes_per_sector == 0 || vol->sectors_per_cluster == 0)
        return -1;
    if (vol->total_sectors == 0 || vol->num_fats == 0 || vol->fat_sectors == 0)
        return -1;
    vol->fat_lba = vol->reserved_sectors;
    vol->root_lba = vol->reserved_sectors + (uint64_t)vol->num_fats * vol->fat_sectors;
    uint64_t root_dir_sectors =
        ((uint64_t)vol->root_entries * 32 + vol->bytes_per_sector - 1) / vol->bytes_per_sector;
    vol->data_lba = vol->root_lba + root_dir_sectors;
    vol->cluster_count = (vol->total_sectors - vol->data_lba) * vol->sectors_per_cluster;
    if (vol->cluster_count < 1)
        return -1;
    return 0;
}

/* Parse the BPB from sector 0 into vol. */
static int fat_parse_bpb(const uint8_t *sector, fat_volume_t *vol) {
    vol->bytes_per_sector = (uint16_t)(sector[11] | (sector[12] << 8));
    vol->sectors_per_cluster = sector[13];
    vol->reserved_sectors = (uint16_t)(sector[14] | (sector[15] << 8));
    vol->num_fats = sector[16];
    vol->root_entries = (uint16_t)(sector[17] | (sector[18] << 8));
    vol->total_sectors = (uint16_t)(sector[19] | (sector[20] << 8));
    if (vol->total_sectors == 0)
        vol->total_sectors = (uint16_t)((uint32_t)sector[32] | ((uint32_t)sector[33] << 8) |
                                        ((uint32_t)sector[34] << 16) | ((uint32_t)sector[35] << 24));
    vol->media = sector[21];
    vol->fat_sectors = (uint16_t)(sector[22] | (sector[23] << 8));
    if (vol->bytes_per_sector != SECTOR_SIZE || vol->sectors_per_cluster != 1 ||
        vol->num_fats == 0 || vol->fat_sectors == 0 || vol->root_entries == 0 ||
        vol->total_sectors == 0)
        return -1;
    return fat_compute_geometry(vol);
}

static int fat_load_fat(const fat_volume_t *vol) {
    for (uint32_t i = 0; i < vol->fat_sectors; ++i) {
        if (ata_read_sector(vol->fat_lba + i, fat_buf + i * SECTOR_SIZE) != 0)
            return -1;
    }
    return 0;
}

static int fat_load_root(const fat_volume_t *vol) {
    uint64_t root_dir_sectors =
        ((uint64_t)vol->root_entries * 32 + vol->bytes_per_sector - 1) / vol->bytes_per_sector;
    for (uint64_t i = 0; i < root_dir_sectors; ++i) {
        if (ata_read_sector(vol->root_lba + i, root_buf + i * SECTOR_SIZE) != 0)
            return -1;
    }
    return 0;
}

/* ---------- Public API ---------- */

int fat_open(fat_volume_t *vol) {
    uint8_t sector[SECTOR_SIZE];
    if (ata_read_sector(0, sector) != 0)
        return -1;
    if (fat_parse_bpb(sector, vol) != 0)
        return -1;
    if (fat_load_fat(vol) != 0 || fat_load_root(vol) != 0)
        return -1;
    return 0;
}

/* Build the BPB sector for the default format. */
static void fat_make_bpb(uint8_t *s) {
    for (uint32_t i = 0; i < SECTOR_SIZE; ++i)
        s[i] = 0;
    s[0] = 0xEB; s[1] = 0x3C; s[2] = 0x90; s[3] = 0x00;
    /* OEM name (offset 3, 8 bytes). */
    const char *oem = "RUBOOK ";
    for (uint32_t i = 0; i < 8; ++i)
        s[3 + i] = (uint8_t)oem[i];
    s[11] = 0x00; s[12] = 0x02; /* bytes per sector = 512 */
    s[13] = 1;                 /* sectors per cluster = 1 */
    s[14] = 0x01; s[15] = 0x00; /* reserved sectors = 1 */
    s[16] = 2;                 /* number of FATs */
    s[17] = 0x00; s[18] = 0x02; /* root entries = 512 */
    s[19] = 0x00; s[20] = 0x80; /* total sectors = 32768 */
    s[21] = 0xF8;             /* media */
    s[22] = 96 & 0xFF; s[23] = 0x00; /* FAT size = 96 sectors */
    s[24] = 32; s[25] = 0x00; /* sectors per track */
    s[26] = 1;                /* heads */
    s[32] = 0x00; s[33] = 0x80; /* total sectors (32-bit) = 32768 */
    s[36] = 0x80; s[37] = 0x00; s[38] = 0x29; /* boot signature */
    /* Volume label (offset 43, 11 bytes) and FS type (offset 54, 8 bytes). */
    const char *label = "RUBOOKOS";
    for (uint32_t i = 0; i < 11; ++i)
        s[43 + i] = (uint8_t)(i < 9 ? label[i] : ' ');
    const char *fstype = "FAT12   ";
    for (uint32_t i = 0; i < 8; ++i)
        s[54 + i] = (uint8_t)fstype[i];
}

int fat_format(fat_volume_t *vol) {
    /* Set up the default volume geometry (16 MiB, 512 B sectors,
       1 sector/cluster, 1 reserved sector, 2 FATs of 96 sectors,
       512 root entries). */
    fat_volume_t v;
    v.total_sectors = FAT12_DEFAULT_TOTAL_SECTORS;
    v.bytes_per_sector = SECTOR_SIZE;
    v.sectors_per_cluster = 1;
    v.reserved_sectors = 1;
    v.num_fats = 2;
    v.root_entries = 512;
    v.fat_sectors = 96;
    if (fat_compute_geometry(&v) != 0)
        return -1;
    *vol = v;

    /* Build the FAT: entry 0 = 0xFF0, entry 1 = 0xFFFF, rest free. */
    for (uint32_t i = 0; i < FAT_BUF_SIZE; ++i)
        fat_buf[i] = 0;
    fat_entry_set(0, 0xFF0);
    fat_entry_set(1, 0xFFFF);

    for (uint32_t i = 0; i < vol->fat_sectors; ++i) {
        if (ata_write_sector(vol->fat_lba + i, fat_buf + i * SECTOR_SIZE) != 0)
            return -1;
    }

    /* Root directory: all free (first byte 0x00 ends the table). */
    for (uint32_t i = 0; i < ROOT_BUF_SIZE; ++i)
        root_buf[i] = 0;
    uint64_t root_dir_sectors =
        ((uint64_t)vol->root_entries * 32 + vol->bytes_per_sector - 1) / vol->bytes_per_sector;
    for (uint64_t i = 0; i < root_dir_sectors; ++i) {
        if (ata_write_sector(vol->root_lba + i, root_buf + i * SECTOR_SIZE) != 0)
            return -1;
    }

    /* Write the BPB last (it is the sector mtools and other tools
       require to recognize the volume). */
    fat_make_bpb(bpb_sector);
    if (ata_write_sector(0, bpb_sector) != 0)
        return -1;

    /* Fill vol from the BPB we just wrote. */
    fat_volume_t parsed;
    if (fat_parse_bpb(bpb_sector, &parsed) != 0)
        return -1;
    *vol = parsed;
    if (fat_load_fat(vol) != 0 || fat_load_root(vol) != 0)
        return -1;
    return 0;
}

/* Convert a plain file name (no path) to an 8.3 on-disk name. */
static int fat_name_to_83(const char *name, char out[11]) {
    const char *dot = NULL;
    for (const char *p = name; *p; ++p) {
        if (*p == '.') {
            dot = p;
            break;
        }
    }
    uint32_t n = dot ? (uint32_t)(dot - name) : strlen(name);
    if (n > 8)
        return -1;
    for (uint32_t i = 0; i < 8; ++i)
        out[i] = (i < n) ? name[i] : ' ';
    out[8] = ' ';
    if (dot) {
        uint32_t m = strlen(dot + 1);
        if (m > 3)
            return -1;
        for (uint32_t i = 0; i < 3; ++i)
            out[8 + i] = (i < m) ? dot[1 + i] : ' ';
    } else {
        out[8] = out[9] = out[10] = ' ';
    }
    return 0;
}

int fat_find(const fat_volume_t *vol, const char *name, int *found) {
    char name83[11];
    if (fat_name_to_83(name, name83) != 0)
        return -1;
    *found = 0;
    for (uint32_t i = 0; i < vol->root_entries; ++i) {
        const uint8_t *e = (const uint8_t *)root_buf + i * 32;
        if (e[0] == 0x00)
            break; /* end of directory */
        if (e[0] == 0xE5)
            continue;
        if (e[0] == name83[0] && memcmp(e, name83, 11) == 0) {
            *found = 1;
            return 0;
        }
    }
    return 0;
}

/* Read a file into buf. Returns 0 on success; -1 on error. */
int fat_read_file(const fat_volume_t *vol, const char *name,
                   uint8_t *buf, uint32_t bufsize, uint32_t *out_size) {
    char name83[11];
    if (fat_name_to_83(name, name83) != 0)
        return -1;
    int found = 0;
    if (fat_find(vol, name, &found) != 0 || !found)
        return -1;
    uint32_t idx = 0;
    for (uint32_t i = 0; i < vol->root_entries; ++i) {
        const uint8_t *e = (const uint8_t *)root_buf + i * 32;
        if (e[0] == 0x00)
            break;
        if (e[0] == 0xE5)
            continue;
        if (memcmp(e, name83, 11) == 0) {
            idx = i;
            break;
        }
    }
    const uint8_t *e = (const uint8_t *)root_buf + idx * 32;
    uint32_t size = (uint32_t)((uint32_t)e[28] | ((uint32_t)e[29] << 8) |
                                ((uint32_t)e[30] << 16) | ((uint32_t)e[31] << 24));
    uint16_t first_clus = (uint16_t)(e[26] | (e[27] << 8));
    if (bufsize < size)
        return -1;
    uint32_t done = 0;
    uint32_t clus = first_clus;
    while (done < size && clus >= 2 && clus < (uint32_t)(2 + vol->cluster_count)) {
        uint64_t lba = vol->data_lba + (clus - 2);
        uint8_t sec[SECTOR_SIZE];
        if (ata_read_sector(lba, sec) != 0)
            return -1;
        uint32_t chunk = size - done;
        if (chunk > SECTOR_SIZE)
            chunk = SECTOR_SIZE;
        for (uint32_t i = 0; i < chunk; ++i)
            buf[done + i] = sec[i];
        done += chunk;
        uint16_t next = fat_entry_get(vol, clus);
        if (next < 2 || next >= 0xFFF8)
            break;
        clus = next;
    }
    if (out_size)
        *out_size = size;
    return 0;
}

/* Write a file into the (empty) root directory of a formatted volume. */
int fat_write_file(const fat_volume_t *vol, const char *name,
                    const uint8_t *data, uint32_t size) {
    char name83[11];
    if (fat_name_to_83(name, name83) != 0)
        return -1;

    int found = 0;
    if (fat_find(vol, name, &found) != 0 || found)
        return -1; /* already exists */

    /* Find the first free cluster. */
    uint32_t clus = 2;
    while (clus < (uint32_t)(2 + vol->cluster_count) && fat_entry_get(vol, clus) != 0)
        ++clus;
    if (clus >= (uint32_t)(2 + vol->cluster_count))
        return -1;

    uint32_t nsec = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;
    if (nsec == 0)
        nsec = 1;

    /* Link the cluster chain. */
    for (uint32_t i = 0; i < nsec; ++i) {
        uint16_t next = (i + 1 < nsec) ? (uint16_t)(clus + i + 1) : 0xFFFF;
        fat_entry_set(clus + i, next);
    }

    /* Write the data sectors (sectors_per_cluster == 1).
       Data sector k belongs to cluster clus + k. */
    uint64_t data_lba_base = vol->data_lba + (clus - 2);
    for (uint32_t k = 0; k < nsec; ++k) {
        uint8_t sec[SECTOR_SIZE];
        for (uint32_t i = 0; i < SECTOR_SIZE; ++i)
            sec[i] = 0;
        uint32_t off = k * SECTOR_SIZE;
        uint32_t chunk = size - off;
        if (chunk > SECTOR_SIZE)
            chunk = SECTOR_SIZE;
        for (uint32_t i = 0; i < chunk; ++i)
            sec[i] = data[off + i];
        if (ata_write_sector(data_lba_base + k, sec) != 0)
            return -1;
    }

    /* Add a directory entry in the root directory. */
    uint32_t slot = 0;
    while (slot < vol->root_entries) {
        if (root_buf[slot * 32] == 0x00)
            break;
        ++slot;
    }
    if (slot >= vol->root_entries)
        return -1;
    uint8_t *e = (uint8_t *)root_buf + slot * 32;
    for (uint32_t i = 0; i < 11; ++i)
        e[i] = (uint8_t)name83[i];
    e[11] = 0x20; /* ATTR_ARCHIVE */
    e[12] = 0x00;
    e[13] = 0x00;
    e[26] = (uint8_t)(clus & 0xFF);
    e[27] = (uint8_t)((clus >> 8) & 0xFF);
    e[28] = (uint8_t)(size & 0xFF);
    e[29] = (uint8_t)((size >> 8) & 0xFF);
    e[30] = (uint8_t)((size >> 16) & 0xFF);
    e[31] = (uint8_t)((size >> 24) & 0xFF);

    /* Persist the root directory. */
    uint64_t root_dir_sectors =
        ((uint64_t)vol->root_entries * 32 + vol->bytes_per_sector - 1) / vol->bytes_per_sector;
    for (uint64_t i = 0; i < root_dir_sectors; ++i) {
        if (ata_write_sector(vol->root_lba + i, root_buf + i * SECTOR_SIZE) != 0)
            return -1;
    }
    return 0;
}
