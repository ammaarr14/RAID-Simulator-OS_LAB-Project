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
        else
            printf("ERROR: unknown command '%s', type 'help'\n", cmd);
    }

    if (have_array)
        raid_close(&arr);
    return 0;
}
