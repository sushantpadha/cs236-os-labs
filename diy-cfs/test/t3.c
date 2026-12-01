// t3.c — Question 5 checkpoint: nice value effect
// Two CPU-bound workers doing identical work.
// Worker A: nice=-10 (higher weight → slower vruntime → scheduled more)
// Worker B: nice=+10 (lower  weight → faster vruntime → scheduled less)
//
// Expected: worker A finishes in significantly fewer ticks than worker B.
// If they finish at the same time → setnice is not affecting vruntime.
//
// Add to Makefile UPROGS: $U/_t3

#include "kernel/types.h"
#include "user/user.h"

#define ITERS     8000000
#define NICE_HIGH (-10)
#define NICE_LOW  ( 10)

static void do_work(void)
{
    volatile long x = 0;
    for (int i = 0; i < ITERS; i++) x += i;
    (void)x;
}

int main(void)
{
    printf("=== t3: nice value effect ===\n");

    // Worker A — high priority
    int pidA = fork();
    if (pidA < 0) { printf("fork failed\n"); exit(1); }
    if (pidA == 0) {
        setnice(NICE_HIGH);
        uint64 start = uptime();
        do_work();
        uint64 end = uptime();
        printf("worker A (nice=%d): %d ticks\n", NICE_HIGH, (int)(end - start));
        exit(0);
    }

    // Worker B — low priority
    int pidB = fork();
    if (pidB < 0) { printf("fork failed\n"); exit(1); }
    if (pidB == 0) {
        setnice(NICE_LOW);
        uint64 start = uptime();
        do_work();
        uint64 end = uptime();
        printf("worker B (nice=%d): %d ticks\n", NICE_LOW, (int)(end - start));
        exit(0);
    }

    wait(0);
    wait(0);

    printf("Expected: worker A ticks << worker B ticks\n");
    printf("=== t3 done ===\n");
    exit(0);
}
