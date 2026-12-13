#include <stdio.h>
#include "raid.h"

const char *raid_level_name(RaidLevel level)
{
    switch (level) {
    case RAID_0: return "RAID 0";
    case RAID_1: return "RAID 1";
    case RAID_5: return "RAID 5";
    }
    return "UNKNOWN";
}

int raid_init(RaidArray *r, RaidLevel level, int num_disks,
              int blocks_per_disk, const char *prefix)
{
    int min = (level == RAID_5) ? 3 : 2;
    if (num_disks < min || num_disks > MAX_DISKS || blocks_per_disk <= 0)
        return -1;

    r->level = level;
    r->num_disks = num_disks;
    r->blocks_per_disk = blocks_per_disk;

    for (int i = 0; i < num_disks; i++) {
        char path[256];
        snprintf(path, sizeof(path), "%s%d.img", prefix, i);
        if (disk_create(&r->disks[i], path, blocks_per_disk) < 0) {
            for (int j = 0; j < i; j++)
                disk_close(&r->disks[j]);
            return -1;
        }
    }
    return 0;
}

int raid_capacity(const RaidArray *r)
{
    switch (r->level) {
    case RAID_0: return r->num_disks * r->blocks_per_disk;
    case RAID_1: return r->blocks_per_disk;
    case RAID_5: return (r->num_disks - 1) * r->blocks_per_disk;
    }
    return 0;
}

int raid_read(RaidArray *r, int lblock, void *buf)
{
    if (lblock < 0 || lblock >= raid_capacity(r))
        return -1;
    switch (r->level) {
    case RAID_0: return raid0_read(r, lblock, buf);
    case RAID_1: return raid1_read(r, lblock, buf);
    case RAID_5: return raid5_read(r, lblock, buf);
    default:     return -1;   
    }
}

int raid_write(RaidArray *r, int lblock, const void *buf)
{
    if (lblock < 0 || lblock >= raid_capacity(r))
        return -1;
    switch (r->level) {
    case RAID_0: return raid0_write(r, lblock, buf);
    case RAID_1: return raid1_write(r, lblock, buf);
    case RAID_5: return raid5_write(r, lblock, buf);
    default:     return -1;   
    }
}

int raid_fail_disk(RaidArray *r, int idx)
{
    if (idx < 0 || idx >= r->num_disks)
        return -1;
    disk_fail(&r->disks[idx]);
    return 0;
}

int raid_rebuild(RaidArray *r, int idx)
{
    if (idx < 0 || idx >= r->num_disks)
        return -1;
    switch (r->level) {
    case RAID_1: return raid1_rebuild(r, idx);
    case RAID_5: return raid5_rebuild(r, idx);
    default:     return -1;   
    }
}

void raid_close(RaidArray *r)
{
    for (int i = 0; i < r->num_disks; i++)
        disk_close(&r->disks[i]);
}
