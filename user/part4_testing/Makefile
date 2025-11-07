CC=gcc
CFLAGS=-O2 -Wall -Wextra
all: fibonacci fibonacci_oven

fibonacci: fibonacci.c
	$(CC) $(CFLAGS) -o $@ $<

fibonacci_oven: fibonacci.c
	$(CC) $(CFLAGS) -DFIB_USE_OVEN -o $@ $<
.PHONY: clean
clean:
	rm fibonacci fibonacci_oven