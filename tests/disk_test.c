#include <stdio.h>
#include <string.h>
#include "disk.h"

static int checks = 0, passed = 0;

static void check(const char *name, int ok)
{
    checks++;
    if (ok) passed++;
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
}

int main(void)
{
    Disk d;
    unsigned char wbuf[BLOCK_SIZE], rbuf[BLOCK_SIZE];

    check("create disk", disk_create(&d, "test_disk.img", 8) == 0);

    memset(wbuf, 'A', BLOCK_SIZE);
    check("write block 3", disk_write(&d, 3, wbuf) == 0);

    memset(rbuf, 0, BLOCK_SIZE);
    check("read block 3", disk_read(&d, 3, rbuf) == 0);
    check("data matches", memcmp(wbuf, rbuf, BLOCK_SIZE) == 0);

    check("out of range block rejected", disk_read(&d, 99, rbuf) == -1);
    check("negative block rejected", disk_read(&d, -1, rbuf) == -1);

    disk_fail(&d);
    check("disk marked failed", disk_is_failed(&d) == 1);
    check("read on failed disk fails", disk_read(&d, 3, rbuf) == -1);
    check("write on failed disk fails", disk_write(&d, 3, wbuf) == -1);

    disk_close(&d);
    printf("\n%d/%d tests passed\n", passed, checks);
    return passed == checks ? 0 : 1;
}
