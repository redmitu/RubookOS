#ifndef RUBOOK_FS_FAT_H
#define RUBOOK_FS_FAT_H

#include <stdint.h>

/* Total sectors used by fat_format(): 32768 sectors = 16 MiB. */
#define FAT12_DEFAULT_TOTAL_SECTORS 32768u

typedef struct {
    uint64_t disk_sectors;
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  num_fats;
    uint16_t root_entries;
    uint16_t total_sectors;
    uint8_t  media;
    uint16_t fat_sectors;
    uint64_t fat_lba;
    uint64_t root_lba;
    uint64_t data_lba;
    uint64_t cluster_count;
} fat_volume_t;

int fat_format(fat_volume_t *vol);
int fat_open(fat_volume_t *vol);
int fat_find(const fat_volume_t *vol, const char *name, int *found);
int fat_read_file(const fat_volume_t *vol, const char *name,
                   uint8_t *buf, uint32_t bufsize, uint32_t *out_size);
int fat_write_file(const fat_volume_t *vol, const char *name,
                    const uint8_t *data, uint32_t size);

#endif
