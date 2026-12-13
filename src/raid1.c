#include "raid.h"


int raid1_read(RaidArray *r, int lblock, void *buf)
{
    for (int i = 0; i < r->num_disks; i++) {
        if (disk_is_failed(&r->disks[i]))
            continue;
        if (disk_read(&r->disks[i], lblock, buf) == 0)
            return 0;
    }
    return -1;   
}

int raid1_write(RaidArray *r, int lblock, const void *buf)
{
    int written = 0;
    for (int i = 0; i < r->num_disks; i++) {
        if (disk_is_failed(&r->disks[i]))
            continue;
        if (disk_write(&r->disks[i], lblock, buf) == 0)
            written++;
    }
    return written > 0 ? 0 : -1;
}


int raid1_rebuild(RaidArray *r, int idx)
{
    unsigned char buf[BLOCK_SIZE];
    int src = -1;

    if (!disk_is_failed(&r->disks[idx]))
        return -1;                       

    for (int i = 0; i < r->num_disks; i++) {
        if (i != idx && !disk_is_failed(&r->disks[i])) {
            src = i;
            break;
        }
    }
    if (src < 0)
        return -1;                       

    if (disk_replace(&r->disks[idx]) < 0)
        return -1;

    for (int b = 0; b < r->blocks_per_disk; b++) {
        if (disk_read(&r->disks[src], b, buf) < 0) return -1;
        if (disk_write(&r->disks[idx], b, buf) < 0) return -1;
    }
    return 0;
}
