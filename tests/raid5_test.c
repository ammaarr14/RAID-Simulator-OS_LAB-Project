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

static int parity_ok(RaidArray *r)
{
    unsigned char acc[BLOCK_SIZE], tmp[BLOCK_SIZE];
    for (int s = 0; s < r->blocks_per_disk; s++) {
        memset(acc, 0, BLOCK_SIZE);
        for (int d = 0; d < r->num_disks; d++) {
            if (disk_read(&r->disks[d], s, tmp) < 0) return 0;
            for (int i = 0; i < BLOCK_SIZE; i++) acc[i] ^= tmp[i];
        }
        for (int i = 0; i < BLOCK_SIZE; i++)
            if (acc[i]) return 0;
    }
    return 1;
}

static int write_all(RaidArray *r, int base)
{
    unsigned char buf[BLOCK_SIZE];
    for (int i = 0; i < raid_capacity(r); i++) {
        memset(buf, base + i, BLOCK_SIZE);
        if (raid_write(r, i, buf) != 0) return 0;
    }
    return 1;
}

static int verify_all(RaidArray *r, int base)
{
    unsigned char exp[BLOCK_SIZE], got[BLOCK_SIZE];
    for (int i = 0; i < raid_capacity(r); i++) {
        memset(exp, base + i, BLOCK_SIZE);
        if (raid_read(r, i, got) != 0 || memcmp(exp, got, BLOCK_SIZE) != 0)
            return 0;
    }
    return 1;
}

int main(void)
{
    RaidArray r;
    unsigned char buf[BLOCK_SIZE];

    check("init RAID 5 (4 disks x 4 blocks)",
          raid_init(&r, RAID_5, 4, 4, "r5_disk") == 0);
    check("capacity is 12 blocks", raid_capacity(&r) == 12);
    check("RAID 5 needs at least 3 disks",
          raid_init(&(RaidArray){0}, RAID_5, 2, 4, "bad") == -1);

    check("write all blocks", write_all(&r, 1));
    check("read back all blocks", verify_all(&r, 1));
    check("parity invariant holds (XOR of each stripe = 0)", parity_ok(&r));

    raid_fail_disk(&r, 2);
    check("degraded read: all data intact with disk 2 failed", verify_all(&r, 1));

    check("degraded write: overwrite all blocks with disk 2 failed",
          write_all(&r, 100));
    check("degraded read returns the new data", verify_all(&r, 100));

    check("rebuild disk 2", raid_rebuild(&r, 2) == 0);
    check("disk 2 healthy again", disk_is_failed(&r.disks[2]) == 0);
    check("data intact after rebuild", verify_all(&r, 100));
    check("parity invariant holds after rebuild", parity_ok(&r));

    raid_fail_disk(&r, 3);
    check("rebuild disk 3", raid_rebuild(&r, 3) == 0);
    check("data and parity OK after second rebuild",
          verify_all(&r, 100) && parity_ok(&r));

    check("rebuild of healthy disk refused", raid_rebuild(&r, 0) == -1);

    raid_fail_disk(&r, 0);
    raid_fail_disk(&r, 1);
    check("two failed disks: read of lost block fails",
          raid_read(&r, 0, buf) == -1);
    check("two failed disks: rebuild impossible", raid_rebuild(&r, 0) == -1);

    raid_close(&r);
    printf("\n%d/%d tests passed\n", passed, checks);
    return passed == checks ? 0 : 1;
}
