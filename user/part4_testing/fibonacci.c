// fibonacci.c
#include <stdio.h>
#include <stdlib.h>
#include <sched.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

#ifndef OVEN_MIN_VALID_WEIGHT
#define OVEN_MIN_VALID_WEIGHT 1500
#endif
#ifndef OVEN_MAX_WEIGHT
#define OVEN_MAX_WEIGHT 10000
#endif

static int choose_weight_from_n(long long n) {
    if (n < 0) n = 0;
    const int base = OVEN_MIN_VALID_WEIGHT;
    const int step = 50;
    long long w = base + step * n;
    if (w >= (OVEN_MAX_WEIGHT - 1)) w = OVEN_MAX_WEIGHT - 1;
    return (int)w;
}

unsigned long long fib(unsigned long long n){
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s [number]\n", argv[0]);
        return 1;
    }

#ifdef FIB_USE_OVEN
    char *end = NULL;
    long long n = strtoll(argv[1], &end, 10);
    if (*argv[1] == '\0' || (end && *end != '\0')) {
        fprintf(stderr, "Invalid number: %s\n", argv[1]);
        return 1;
    }

    struct sched_param sp = {0};
    sp.sched_priority = choose_weight_from_n(n);

    if (sched_setscheduler(0, 8, &sp) != 0) {
        fprintf(stderr, "OVEN scheduling policy does not exist\n");
        return 1;
    }
#endif

    printf("fib(%s) = %llu\n", argv[1], fib(strtoull(argv[1], NULL, 10)));
    return (int)fib(strtoull(argv[1], NULL, 10));
}