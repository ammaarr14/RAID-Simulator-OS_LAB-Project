#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include "disk.h"


int disk_create(Disk *d, const char *path, int num_blocks)
{
    d->fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (d->fd < 0)
        return -1;

    if (ftruncate(d->fd, (off_t)num_blocks * BLOCK_SIZE) < 0) {
        close(d->fd);
        return -1;
    }

    strncpy(d->path, path, sizeof(d->path) - 1);
    d->path[sizeof(d->path) - 1] = '\0';
    d->num_blocks = num_blocks;
    d->failed = 0;
    return 0;
}


int disk_read(Disk *d, int block_no, void *buf)
{
    if (d->failed)
        return -1;
    if (block_no < 0 || block_no >= d->num_blocks)
        return -1;

    if (lseek(d->fd, (off_t)block_no * BLOCK_SIZE, SEEK_SET) < 0)
        return -1;
    if (read(d->fd, buf, BLOCK_SIZE) != BLOCK_SIZE)
        return -1;
    return 0;
}


int disk_write(Disk *d, int block_no, const void *buf)
{
    if (d->failed)
        return -1;
    if (block_no < 0 || block_no >= d->num_blocks)
        return -1;

    if (lseek(d->fd, (off_t)block_no * BLOCK_SIZE, SEEK_SET) < 0)
        return -1;
    if (write(d->fd, buf, BLOCK_SIZE) != BLOCK_SIZE)
        return -1;
    return 0;
}


void disk_fail(Disk *d)
{
    d->failed = 1;
}

int disk_is_failed(const Disk *d)
{
    return d->failed;
}

void disk_close(Disk *d)
{
    close(d->fd);
}

int disk_replace(Disk *d)
{
    off_t size = (off_t)d->num_blocks * BLOCK_SIZE;
    if (ftruncate(d->fd, 0) < 0)
        return -1;
    if (ftruncate(d->fd, size) < 0)
        return -1;
    d->failed = 0;
    return 0;
}
