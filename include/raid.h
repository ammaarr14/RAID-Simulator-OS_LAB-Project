#ifndef RAID_H
#define RAID_H

#include "disk.h"

#define MAX_DISKS 8

typedef enum { RAID_0, RAID_1, RAID_5 } RaidLevel;

typedef struct {
    RaidLevel level;
    Disk disks[MAX_DISKS];
    int num_disks;
    int blocks_per_disk;
} RaidArray;


int  raid_init(RaidArray *r, RaidLevel level, int num_disks,
               int blocks_per_disk, const char *prefix);
int  raid_capacity(const RaidArray *r);       
int  raid_read(RaidArray *r, int lblock, void *buf);
int  raid_write(RaidArray *r, int lblock, const void *buf);
int  raid_fail_disk(RaidArray *r, int idx);
int  raid_rebuild(RaidArray *r, int idx);
void raid_close(RaidArray *r);
const char *raid_level_name(RaidLevel level);

int raid0_read(RaidArray *r, int lblock, void *buf);
int raid0_write(RaidArray *r, int lblock, const void *buf);

int raid1_read(RaidArray *r, int lblock, void *buf);
int raid1_write(RaidArray *r, int lblock, const void *buf);
int raid1_rebuild(RaidArray *r, int idx);

int raid5_read(RaidArray *r, int lblock, void *buf);
int raid5_write(RaidArray *r, int lblock, const void *buf);
int raid5_rebuild(RaidArray *r, int idx);
#endif
