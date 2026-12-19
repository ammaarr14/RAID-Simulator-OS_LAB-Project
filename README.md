# RAID Simulator

An Operating Systems semester project (Group [6]). A C simulator of **RAID 0, RAID 1 and RAID 5** that shows how data is spread across several disks, what happens when a disk fails, and how a failed disk is rebuilt (by copying a mirror for RAID 1, or by XOR parity for RAID 5).

**Course:** Operating Systems | **Instructor:** [Sabira Feroz]

## Members

| Name | Roll number |
|---|---|
| Muhammad Ammaar Abdullah | 01-134242-073 |
| Noor ul Hassan | 01-134242-106 |
| Talha Saeed | 01-134242-094 |

## Requirements

Ubuntu 22.04 or later (native, VM or WSL2), with `gcc` and `make`.

## Build

```
make
```
This builds the simulator `raid_sim` and the test programs. `make clean` removes all build files and disk images.

## Run

Interactive mode:
```
./raid_sim
```
Script mode (reads commands from a file, handy for demos and tests):
```
./raid_sim < samples/demo_raid5_rebuild.in
```

## Commands

| Command | What it does |
|---|---|
| `create <0\|1\|5> <disks> <blocks>` | Create an array (RAID 0 and 1 need 2+ disks, RAID 5 needs 3+, max 8) |
| `write <block> <text>` | Write text (up to 511 characters) into a logical block |
| `read <block>` | Show the text stored in a block |
| `fail <disk>` | Simulate a disk failure |
| `rebuild <disk>` | Replace a failed disk with a blank one and rebuild its data |
| `status` | Show the level, usable capacity and which disks are OK or FAILED |
| `help` | List the commands |
| `quit` | Exit |

Blocks are 512 bytes. Each simulated disk is a file named `disk0.img`, `disk1.img`, and so on, created in the folder you run the program from.

## Example session (RAID 5)

```
raid> create 5 4 8
Created RAID 5: 4 disks x 8 blocks, 24 usable blocks
raid> write 0 hello
Wrote 5 bytes to block 0
raid> fail 0
Disk 0 failed
raid> read 0
Block 0: "hello"
raid> rebuild 0
Disk 0 rebuilt and back online
```
After disk 0 fails, block 0 is still readable: it is reconstructed from the other disks and the parity block. More examples with full output are in `samples/`.

## Tests

```
make test        # unit tests for the disk layer and each RAID level (49 checks)
make cli-test    # end-to-end tests: runs the 6 scripts in tests/cli and compares output
```

## Project structure

```
├── README.md
├── Makefile
├── src/        C source files (disk layer, RAID 0/1/5, command-line interface)
├── include/    header files (disk.h, raid.h)
├── tests/      unit tests, CLI test scripts (tests/cli) and expected outputs
├── docs/       report, slides, diagrams
└── samples/    sample inputs and outputs
```
