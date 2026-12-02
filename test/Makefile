# Host tests (simulation with fake firmware calls; not a hardware test). Run from the repo root: make -C test
CC ?= cc
CFLAGS = -O2 -g -Wall -Wextra -Wno-unused-parameter -DOP1_HOST -I../src -fsanitize=address,undefined
SRC = test_tarot.c host_plat.c ../src/tarot_core.c ../src/inflate.c ../src/tarot_data.c

all: run
test_tarot: $(SRC) ../src/tarot_screen.c ../src/tarot.h host_plat.h host_widths.h
	$(CC) $(CFLAGS) -o $@ $(SRC)
run: test_tarot
	cd .. && mkdir -p build/host && ASAN_OPTIONS=detect_leaks=0 ./test/test_tarot --shots
clean:
	rm -f test_tarot
.PHONY: all run clean
