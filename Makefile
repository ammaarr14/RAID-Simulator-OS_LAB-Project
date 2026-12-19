CC      = gcc
CFLAGS  = -Wall -Wextra -g -Iinclude
SRCS    = $(filter-out src/main.c, $(wildcard src/*.c))
OBJS    = $(SRCS:src/%.c=build/%.o)
TESTS   = disk_test raid0_test raid1_test raid5_test

all: raid_sim $(TESTS)

raid_sim: src/main.c $(OBJS)
	$(CC) $(CFLAGS) src/main.c $(OBJS) -o raid_sim

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

%_test: tests/%_test.c $(OBJS)
	$(CC) $(CFLAGS) $< $(OBJS) -o $@

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t =="; ./$$t || exit 1; done

clean:
	rm -rf build raid_sim $(TESTS) *.img

cli-test: raid_sim
	bash tests/run_cli_tests.sh
