#include <stdio.h>
#include <stdlib.h>

static unsigned long long fib(unsigned long long n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s [number]\n", argv[0]);
        return 1;
    }
    return (int)fib(strtoull(argv[1], NULL, 10));
}