// t4.c — Question 6: fairness benchmark
//
// Spawns 4 CPU-bound workers with different nice values.
// Each counts how many work units it completes in DURATION ticks.
// The ratio of units should approximate the ratio of weights from the table.
//
// Nice values:  -10,   0,  +5, +15
// Weights:     9548, 1024, 335,  36
// Ideal ratios: 9548 : 1024 : 335 : 36  (roughly 265 : 28 : 9 : 1)
//
// Your writeup (Q6b) must explain why the observed ratios differ
// from the ideal, with at least two distinct reasons.
//
// Add to Makefile UPROGS: $U/_t4

#include "kernel/types.h"
#include "user/user.h"

#define NWORKERS  4
#define DURATION  100          // ticks each worker runs
#define UNIT_SIZE 10000        // iterations per counted "unit"

static int nices[NWORKERS] = { -10, 0, 5, 15 };

// Each worker: spin for DURATION ticks counting units completed.
static void worker_main(int id)
{
    setnice(nices[id]);

    uint64 start = uptime();
    long   units = 0;

    while ((int)(uptime() - start) < DURATION) {
        volatile int x = 0;
        for (int i = 0; i < UNIT_SIZE; i++) x++;
        (void)x;
        units++;
    }

    printf("worker %d (nice=%+3d): %ld units\n", id, nices[id], units);
    exit(0);
}

int main(void)
{
    printf("=== t4: fairness benchmark ===\n");
    printf("Spawning %d workers for %d ticks each\n", NWORKERS, DURATION);
    printf("Expected weight ratios: 9548 : 1024 : 335 : 36\n\n");

    for (int i = 0; i < NWORKERS; i++) {
        int pid = fork();
        if (pid < 0) { printf("fork failed at worker %d\n", i); exit(1); }
        if (pid == 0) worker_main(i);
    }

    for (int i = 0; i < NWORKERS; i++) wait(0);

    printf("\nCompute observed_ratio = units[i] / units[3] for each worker.\n");
    printf("Compare to ideal_ratio = weight[i] / weight[3].\n");
    printf("Explain the discrepancy in your writeup (Q6b).\n");
    printf("=== t4 done ===\n");
    exit(0);
}
