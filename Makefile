CC      = gcc
CFLAGS  = -Wall -Wextra -g -Iinclude
SRCS    = $(filter-out src/main.c, $(wildcard src/*.c))
OBJS    = $(SRCS:src/%.c=build/%.o)

all: disk_test

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

disk_test: $(OBJS) tests/disk_test.c
	$(CC) $(CFLAGS) $(OBJS) tests/disk_test.c -o disk_test

test: disk_test
	./disk_test

clean:
	rm -rf build disk_test *.img
