#include <stdio.h>
#include <string.h>
#include "raid.h"

static int checks = 0, passed = 0;

static void check(const char *name, int ok)
{
    checks++;
    if (ok) passed++;
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
}

int main(void)
{
    RaidArray r;
    unsigned char wbuf[BLOCK_SIZE], rbuf[BLOCK_SIZE];

    check("init RAID 0 (3 disks x 4 blocks)",
          raid_init(&r, RAID_0, 3, 4, "r0_disk") == 0);
    check("capacity is 12 blocks", raid_capacity(&r) == 12);

    int ok = 1;
    for (int i = 0; i < 12; i++) {
        memset(wbuf, i + 1, BLOCK_SIZE);
        if (raid_write(&r, i, wbuf) != 0) ok = 0;
    }
    check("write all 12 blocks", ok);

    ok = 1;
    for (int i = 0; i < 12; i++) {
        memset(wbuf, i + 1, BLOCK_SIZE);
        if (raid_read(&r, i, rbuf) != 0 || memcmp(wbuf, rbuf, BLOCK_SIZE) != 0)
            ok = 0;
    }
    check("read back all 12 blocks correctly", ok);

    memset(wbuf, 5, BLOCK_SIZE);
    check("block 4 stored on disk1 block1",
          disk_read(&r.disks[1], 1, rbuf) == 0 &&
          memcmp(wbuf, rbuf, BLOCK_SIZE) == 0);

    check("out of range rejected", raid_read(&r, 12, rbuf) == -1);

    raid_fail_disk(&r, 1);
    check("block on failed disk unreadable (data lost)",
          raid_read(&r, 1, rbuf) == -1);
    check("block on healthy disk still readable",
          raid_read(&r, 0, rbuf) == 0);
    check("RAID 0 cannot rebuild", raid_rebuild(&r, 1) == -1);

    raid_close(&r);
    printf("\n%d/%d tests passed\n", passed, checks);
    return passed == checks ? 0 : 1;
}
