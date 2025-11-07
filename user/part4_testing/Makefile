CC=gcc
CFLAGS=-O2 -Wall -Wextra

all: fibonacci cfs_fibonacci

fibonacci: fibonacci.c
	$(CC) $(CFLAGS) -o $@ $<

cfs_fibonacci: cfs_fibonacci.c
	$(CC) $(CFLAGS) -o $@ $<

.PHONY: clean
clean:
	rm -f fibonacci cfs_fibonacci