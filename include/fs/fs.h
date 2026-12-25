#ifndef RUBOOK_FS_FS_H
#define RUBOOK_FS_FS_H

/* Install RubookOS: format the attached ATA disk as FAT12 and copy the
   kernel image (payload) into the filesystem as kernel.elf. */
int fs_install(void);

#endif
