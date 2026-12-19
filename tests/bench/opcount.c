#include <stdio.h>
#include <string.h>
#include "raid.h"
static long nr, nw;
int __real_disk_read(Disk *d, int b, void *buf);
int __real_disk_write(Disk *d, int b, const void *buf);
int __wrap_disk_read(Disk *d, int b, void *buf){ nr++; return __real_disk_read(d,b,buf); }
int __wrap_disk_write(Disk *d, int b, const void *buf){ nw++; return __real_disk_write(d,b,buf); }
static void reset(void){ nr = nw = 0; }
static void row(const char *what){ printf("%s,%ld,%ld\n", what, nr, nw); }
int main(void){
    unsigned char buf[BLOCK_SIZE]; memset(buf, 7, BLOCK_SIZE);
    RaidLevel lv[3] = {RAID_0, RAID_1, RAID_5};
    for (int i = 0; i < 3; i++) {
        RaidArray r; raid_init(&r, lv[i], 4, 8, "ob");
        printf("# %s\n", raid_level_name(lv[i]));
        raid_write(&r, 0, buf);
        reset(); raid_write(&r, 0, buf); row("normal_write");
        reset(); raid_read(&r, 0, buf);  row("normal_read");
        raid_fail_disk(&r, 0);   /* disk 0 holds block 0 in all three layouts */
        reset(); int rc = raid_read(&r, 0, buf);  if (rc==0) row("degraded_read"); else printf("degraded_read,FAIL,FAIL\n");
        reset(); rc = raid_write(&r, 0, buf);     if (rc==0) row("degraded_write"); else printf("degraded_write,FAIL,FAIL\n");
        reset(); rc = raid_rebuild(&r, 0);        if (rc==0) row("rebuild_8_blocks"); else printf("rebuild_8_blocks,FAIL,FAIL\n");
        printf("capacity,%d,%d\n", raid_capacity(&r), r.num_disks*r.blocks_per_disk);
        raid_close(&r);
    }
    return 0;
}
