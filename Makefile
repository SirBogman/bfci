CC ?= cc
CFLAGS ?= -Wall -Wextra -O3

SOURCES := bfci.c $(wildcard src/*.c)

.PHONY: all test clean

all: bfci

bfci: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

test: bfci
	sh tests/test.sh ./bfci

clean:
	rm -f bfci
