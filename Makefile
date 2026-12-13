CC      = gcc
CFLAGS  = -Wall -Wextra -g -Iinclude
SRCS    = $(filter-out src/main.c, $(wildcard src/*.c))
OBJS    = $(SRCS:src/%.c=build/%.o)
TESTS   = disk_test raid0_test raid1_test raid5_test

all: $(TESTS)

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

%_test: tests/%_test.c $(OBJS)
	$(CC) $(CFLAGS) $< $(OBJS) -o $@

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t =="; ./$$t || exit 1; done

clean:
	rm -rf build $(TESTS) *.img
