// t2.c — Question 4 checkpoint: no starvation
// Spawns a CPU hog at nice=-15 alongside a low-priority worker at nice=15.
// The low-priority worker MUST complete all 10 rounds.
// If rounds never print → starvation bug → check min_vruntime() init.
//
// Requires: setnice syscall (Question 5) to be implemented first.
// Without setnice, both processes run at equal weight — test still passes
// trivially; add setnice calls once that question is done.
//
// Add to Makefile UPROGS: $U/_t2

#include "kernel/types.h"
#include "user/user.h"

#define HOG_NICE    (-15)
#define WORKER_NICE  (15)
#define ROUNDS        10
#define WORK_PER_ROUND 2000000

static void spin(int n)
{
    volatile int x = 0;
    for (int i = 0; i < n; i++) x++;
    (void)x;
}

int main(void)
{
    printf("=== t2: no-starvation test ===\n");
    printf("hog nice=%d  worker nice=%d\n", HOG_NICE, WORKER_NICE);

    // Spawn the CPU hog — runs forever until killed
    int hog = fork();
    if (hog < 0) { printf("fork failed\n"); exit(1); }
    if (hog == 0) {
        setnice(HOG_NICE);
        for (;;) spin(100000);   // infinite spin
    }

    // Spawn the low-priority worker
    int worker = fork();
    if (worker < 0) { printf("fork failed\n"); exit(1); }
    if (worker == 0) {
        setnice(WORKER_NICE);
        for (int r = 0; r < ROUNDS; r++) {
            spin(WORK_PER_ROUND);
            printf("low-prio worker completed round %d\n", r);
        }
        printf("low-prio worker DONE (%d rounds)\n", ROUNDS);
        exit(0);
    }

    // Wait for worker to finish, then reap hog
    wait(0);        // worker exits
    kill(hog);
    wait(0);        // hog

    printf("=== t2 done ===\n");
    exit(0);
}
