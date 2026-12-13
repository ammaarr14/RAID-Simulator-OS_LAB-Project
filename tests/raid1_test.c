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
    unsigned char wbuf[BLOCK_SIZE], rbuf[BLOCK_SIZE], rbuf2[BLOCK_SIZE];

    check("init RAID 1 (2 disks x 4 blocks)",
          raid_init(&r, RAID_1, 2, 4, "r1_disk") == 0);
    check("capacity is 4 blocks", raid_capacity(&r) == 4);

    int ok = 1;
    for (int i = 0; i < 4; i++) {
        memset(wbuf, i + 10, BLOCK_SIZE);
        if (raid_write(&r, i, wbuf) != 0) ok = 0;
    }
    check("write all blocks", ok);

    ok = 1;
    for (int i = 0; i < 4; i++) {
        disk_read(&r.disks[0], i, rbuf);
        disk_read(&r.disks[1], i, rbuf2);
        if (memcmp(rbuf, rbuf2, BLOCK_SIZE) != 0) ok = 0;
    }
    check("both disks hold identical data (mirrored)", ok);

    raid_fail_disk(&r, 0);
    ok = 1;
    for (int i = 0; i < 4; i++) {
        memset(wbuf, i + 10, BLOCK_SIZE);
        if (raid_read(&r, i, rbuf) != 0 || memcmp(wbuf, rbuf, BLOCK_SIZE) != 0)
            ok = 0;
    }
    check("degraded read works with disk 0 failed", ok);

    memset(wbuf, 99, BLOCK_SIZE);
    check("degraded write works", raid_write(&r, 2, wbuf) == 0);

    check("cannot rebuild a healthy disk", raid_rebuild(&r, 1) == -1);
    check("rebuild failed disk 0", raid_rebuild(&r, 0) == 0);
    check("disk 0 healthy again", disk_is_failed(&r.disks[0]) == 0);

    ok = 1;
    for (int i = 0; i < 4; i++) {
        disk_read(&r.disks[0], i, rbuf);
        disk_read(&r.disks[1], i, rbuf2);
        if (memcmp(rbuf, rbuf2, BLOCK_SIZE) != 0) ok = 0;
    }
    check("disks identical after rebuild", ok);

    memset(wbuf, 99, BLOCK_SIZE);
    check("rebuilt disk has data written during degraded mode",
          disk_read(&r.disks[0], 2, rbuf) == 0 &&
          memcmp(wbuf, rbuf, BLOCK_SIZE) == 0);

    raid_fail_disk(&r, 0);
    raid_fail_disk(&r, 1);
    check("all disks failed: read fails", raid_read(&r, 0, rbuf) == -1);
    check("all disks failed: rebuild impossible", raid_rebuild(&r, 0) == -1);

    raid_close(&r);
    printf("\n%d/%d tests passed\n", passed, checks);
    return passed == checks ? 0 : 1;
}
