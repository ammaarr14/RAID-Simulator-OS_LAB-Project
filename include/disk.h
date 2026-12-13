#ifndef DISK_H
#define DISK_H

#define BLOCK_SIZE 512

typedef struct {
    int  fd;
    char path[256];
    int  num_blocks;
    int  failed;
} Disk;

int  disk_create(Disk *d, const char *path, int num_blocks);
int  disk_read(Disk *d, int block_no, void *buf);
int  disk_write(Disk *d, int block_no, const void *buf);
void disk_fail(Disk *d);
int  disk_is_failed(const Disk *d);
void disk_close(Disk *d);
int  disk_replace(Disk *d);   
#endif
