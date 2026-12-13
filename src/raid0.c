#include "raid.h"

int raid0_read(RaidArray *r, int lblock, void *buf)
{
    int disk   = lblock % r->num_disks;
    int pblock = lblock / r->num_disks;
    return disk_read(&r->disks[disk], pblock, buf);
}

int raid0_write(RaidArray *r, int lblock, const void *buf)
{
    int disk   = lblock % r->num_disks;
    int pblock = lblock / r->num_disks;
    return disk_write(&r->disks[disk], pblock, buf);
}
