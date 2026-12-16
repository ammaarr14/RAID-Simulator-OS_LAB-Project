#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "raid.h"

static RaidArray arr;
static int have_array = 0;

static void cmd_help(void)
{
    printf("Commands:\n");
    printf("  create <0|1|5> <disks> <blocks>  create a new array\n");
    printf("  write <block> <text>             write text into a block\n");
    printf("  read <block>                     show the text in a block\n");
    printf("  fail <disk>                      simulate a disk failure\n");
    printf("  rebuild <disk>                   rebuild a failed disk\n");
    printf("  status                           show array and disk state\n");
    printf("  help                             show this help\n");
    printf("  quit                             exit\n");
}

static void cmd_create(const char *args)
{
    int level, disks, blocks;
    RaidLevel lv;

    if (sscanf(args, "%d %d %d", &level, &disks, &blocks) != 3) {
        printf("ERROR: usage: create <0|1|5> <disks> <blocks>\n");
        return;
    }
    if (level == 0)      lv = RAID_0;
    else if (level == 1) lv = RAID_1;
    else if (level == 5) lv = RAID_5;
    else {
        printf("ERROR: level must be 0, 1 or 5\n");
        return;
    }

    if (have_array) {           
        raid_close(&arr);
        have_array = 0;
    }
    if (raid_init(&arr, lv, disks, blocks, "disk") != 0) {
        printf("ERROR: cannot create array (RAID 0/1 need 2+ disks, "
               "RAID 5 needs 3+, max %d, blocks must be > 0)\n", MAX_DISKS);
        return;
    }
    have_array = 1;
    printf("Created %s: %d disks x %d blocks, %d usable blocks\n",
           raid_level_name(lv), disks, blocks, raid_capacity(&arr));
}

static void cmd_status(void)
{
    if (!have_array) {
        printf("ERROR: no array yet, use 'create' first\n");
        return;
    }
    printf("%s | %d disks | %d usable blocks\n",
           raid_level_name(arr.level), arr.num_disks, raid_capacity(&arr));
    for (int i = 0; i < arr.num_disks; i++)
        printf("  disk %d: %s\n", i,
               disk_is_failed(&arr.disks[i]) ? "FAILED" : "OK");
}

static int require_array(void)
{
    if (!have_array) {
        printf("ERROR: no array yet, use 'create' first\n");
        return 0;
    }
    return 1;
}

static const char *parse_int(const char *s, int *out)
{
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s)
        return NULL;
    *out = (int)v;
    return end;
}

static int parse_single_int(const char *args, int *out)
{
    const char *end = parse_int(args, out);
    if (!end)
        return 0;
    while (*end == ' ' || *end == '\t') end++;
    return *end == '\0';
}

static void cmd_write(const char *args)
{
    int block;
    unsigned char buf[BLOCK_SIZE];

    if (!require_array())
        return;

    const char *text = parse_int(args, &block);
    if (text) {
        while (*text == ' ' || *text == '\t') text++;
    }
    if (!text || *text == '\0') {
        printf("ERROR: usage: write <block> <text>\n");
        return;
    }
    if (strlen(text) >= BLOCK_SIZE) {
        printf("ERROR: text too long (max %d characters)\n", BLOCK_SIZE - 1);
        return;
    }

    memset(buf, 0, BLOCK_SIZE);
    memcpy(buf, text, strlen(text));

    if (raid_write(&arr, block, buf) != 0) {
        printf("ERROR: cannot write block %d (valid blocks are 0-%d, "
               "or too many disks have failed)\n",
               block, raid_capacity(&arr) - 1);
        return;
    }
    printf("Wrote %zu bytes to block %d\n", strlen(text), block);
}

static void cmd_read(const char *args)
{
    int block;
    unsigned char buf[BLOCK_SIZE + 1];

    if (!require_array())
        return;
    if (!parse_single_int(args, &block)) {
        printf("ERROR: usage: read <block>\n");
        return;
    }

    memset(buf, 0, sizeof(buf));
    if (raid_read(&arr, block, buf) != 0) {
        printf("ERROR: cannot read block %d (invalid block, failed disk, "
               "or data lost)\n", block);
        return;
    }
    buf[BLOCK_SIZE] = '\0';

    if (buf[0] == '\0')
        printf("Block %d: (empty)\n", block);
    else
        printf("Block %d: \"%s\"\n", block, (char *)buf);
}

static void cmd_fail(const char *args)
{
    int idx;

    if (!require_array())
        return;
    if (!parse_single_int(args, &idx)) {
        printf("ERROR: usage: fail <disk>\n");
        return;
    }
    if (idx < 0 || idx >= arr.num_disks) {
        printf("ERROR: disk must be between 0 and %d\n", arr.num_disks - 1);
        return;
    }
    if (disk_is_failed(&arr.disks[idx])) {
        printf("ERROR: disk %d has already failed\n", idx);
        return;
    }

    raid_fail_disk(&arr, idx);
    printf("Disk %d failed\n", idx);
    if (arr.level == RAID_0)
        printf("WARNING: RAID 0 has no redundancy, data on this disk is lost\n");
}

static void cmd_rebuild(const char *args)
{
    int idx;

    if (!require_array())
        return;
    if (!parse_single_int(args, &idx)) {
        printf("ERROR: usage: rebuild <disk>\n");
        return;
    }
    if (idx < 0 || idx >= arr.num_disks) {
        printf("ERROR: disk must be between 0 and %d\n", arr.num_disks - 1);
        return;
    }
    if (!disk_is_failed(&arr.disks[idx])) {
        printf("ERROR: disk %d has not failed, nothing to rebuild\n", idx);
        return;
    }
    if (arr.level == RAID_0) {
        printf("ERROR: RAID 0 cannot rebuild, it has no redundancy\n");
        return; }
    if (raid_rebuild(&arr, idx) != 0) {
        printf("ERROR: rebuild failed, too many failed disks so the data "
               "cannot be recovered\n");
        return;
    }
    	printf("Disk %d rebuilt and back online\n", idx);
}

int main(void)
{
    char line[512];
    int interactive = isatty(STDIN_FILENO);

    if (interactive)
        printf("RAID Simulator. Type 'help' for commands.\n");

    while (1) {
        if (interactive) {
            printf("raid> ");
            fflush(stdout);
        }
        if (!fgets(line, sizeof(line), stdin))
            break;                               
        line[strcspn(line, "\r\n")] = '\0';

        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0')
            continue;                          
        if (*p == '#') {                         
            if (!interactive) printf("%s\n", p);
            continue;
        }
        if (!interactive)
            printf("raid> %s\n", p);             

        char *cmd  = strtok(p, " \t");
        char *args = strtok(NULL, "");           
        if (!args) args = "";
        while (*args == ' ' || *args == '\t') args++;

        if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0)
            break;
        else if (strcmp(cmd, "help") == 0)    cmd_help();
        else if (strcmp(cmd, "create") == 0)  cmd_create(args);
        else if (strcmp(cmd, "status") == 0)  cmd_status();
        else if (strcmp(cmd, "write") == 0)   cmd_write(args);
        else if (strcmp(cmd, "read") == 0)    cmd_read(args);
        else if (strcmp(cmd, "fail") == 0)    cmd_fail(args);
        else if (strcmp(cmd, "rebuild") == 0) cmd_rebuild(args);
        else
            printf("ERROR: unknown command '%s', type 'help'\n", cmd);
    }

    if (have_array)
        raid_close(&arr);
    return 0;
}
