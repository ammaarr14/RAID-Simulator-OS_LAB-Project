#include <string.h>
#include "raid.h"

static void xor_into(unsigned char *dst, const unsigned char *src)
{
    for (int i = 0; i < BLOCK_SIZE; i++)
        dst[i] ^= src[i];
}

static int parity_disk(const RaidArray *r, int stripe)
{
    return (r->num_disks - 1) - (stripe % r->num_disks);
}

static void map_block(const RaidArray *r, int lblock,
                      int *stripe, int *ddisk, int *pdisk)
{
    int n = r->num_disks;
    int idx = lblock % (n - 1);
    *stripe = lblock / (n - 1);
    *pdisk  = parity_disk(r, *stripe);
    *ddisk  = (idx < *pdisk) ? idx : idx + 1;   
}

static int reconstruct(RaidArray *r, int stripe, int missing, unsigned char *out)
{
    unsigned char tmp[BLOCK_SIZE];
    memset(out, 0, BLOCK_SIZE);
    for (int i = 0; i < r->num_disks; i++) {
        if (i == missing)
            continue;
        if (disk_read(&r->disks[i], stripe, tmp) < 0)
            return -1;                 
        xor_into(out, tmp);
    }
    return 0;
}

int raid5_read(RaidArray *r, int lblock, void *buf)
{
    int stripe, ddisk, pdisk;
    map_block(r, lblock, &stripe, &ddisk, &pdisk);

    if (!disk_is_failed(&r->disks[ddisk]))
        return disk_read(&r->disks[ddisk], stripe, buf);

    return reconstruct(r, stripe, ddisk, buf);
}

int raid5_write(RaidArray *r, int lblock, const void *buf)
{
    int stripe, ddisk, pdisk;
    unsigned char old_data[BLOCK_SIZE], parity[BLOCK_SIZE], tmp[BLOCK_SIZE];

    map_block(r, lblock, &stripe, &ddisk, &pdisk);
    Disk *d = &r->disks[ddisk];
    Disk *p = &r->disks[pdisk];

    if (disk_is_failed(p))
        return disk_write(d, stripe, buf);

    if (disk_is_failed(d)) {
        memcpy(parity, buf, BLOCK_SIZE);
        for (int i = 0; i < r->num_disks; i++) {
            if (i == ddisk || i == pdisk)
                continue;
            if (disk_read(&r->disks[i], stripe, tmp) < 0)
                return -1;
            xor_into(parity, tmp);
        }
        return disk_write(p, stripe, parity);
    }

    if (disk_read(d, stripe, old_data) < 0) return -1;
    if (disk_read(p, stripe, parity) < 0)   return -1;
    xor_into(parity, old_data);
    xor_into(parity, (const unsigned char *)buf);

    if (disk_write(d, stripe, buf) < 0)    return -1;
    if (disk_write(p, stripe, parity) < 0) return -1;
    return 0;
}

int raid5_rebuild(RaidArray *r, int idx)
{
    unsigned char block[BLOCK_SIZE];

    if (!disk_is_failed(&r->disks[idx]))
        return -1;
    for (int i = 0; i < r->num_disks; i++)
        if (i != idx && disk_is_failed(&r->disks[i]))
            return -1;                 

    if (disk_replace(&r->disks[idx]) < 0)
        return -1;

    for (int s = 0; s < r->blocks_per_disk; s++) {
        if (reconstruct(r, s, idx, block) < 0)
            return -1;
        if (disk_write(&r->disks[idx], s, block) < 0)
            return -1;
    }
    return 0;
}
