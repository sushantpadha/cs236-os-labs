// t5.c — Bonus / Q6c: sleep-wakeup vruntime lag
//
// Demonstrates the "sleeping process catches up on wakeup" phenomenon.
// A sleeper wakes up with stale (low) vruntime and gets a burst of CPU.
//
// Run this and observe: after the sleeper wakes, does the spinner get
// starved for a while? How long does the burst last?
// This motivates the Linux fix: cap vruntime on wakeup to min_vruntime().
//
// Add to Makefile UPROGS: $U/_t5

#include "kernel/types.h"
#include "user/user.h"

#define SLEEP_TICKS  40     // how long the sleeper sleeps
#define SPIN_ROUNDS  20     // how many rounds the spinner does while sleeper sleeps

static void spin_round(int n)
{
    volatile long x = 0;
    for (int i = 0; i < n; i++) x++;
    (void)x;
}

int main(void)
{
    printf("=== t5: sleep/wakeup vruntime lag ===\n");

    // Spinner: runs continuously, counts rounds
    int spinner = fork();
    if (spinner < 0) { printf("fork failed\n"); exit(1); }
    if (spinner == 0) {
        setnice(0);
        for (int r = 0; ; r++) {
            spin_round(500000);
            printf("spinner round %d at tick %d\n", r, (int)uptime());
        }
    }

    // Sleeper: sleeps for a while, then wakes and claims CPU
    int sleeper = fork();
    if (sleeper < 0) { printf("fork failed\n"); exit(1); }
    if (sleeper == 0) {
        setnice(0);
        printf("sleeper: going to sleep for %d ticks\n", SLEEP_TICKS);
        sleep(SLEEP_TICKS);
        printf("sleeper: woke up at tick %d — expect CPU burst below\n", (int)uptime());
        // Do a burst of work after wakeup
        for (int i = 0; i < 10; i++) {
            spin_round(500000);
            printf("sleeper burst %d at tick %d\n", i, (int)uptime());
        }
        printf("sleeper: burst done\n");
        exit(0);
    }

    // Parent waits for sleeper, then kills spinner
    wait(0);        // sleeper
    kill(spinner);
    wait(0);        // spinner

    printf("\nObservation: notice how spinner rounds slow down or pause\n");
    printf("             right after the sleeper wakes (its vruntime is far behind).\n");
    printf("Fix (optional): in wakeup(), set p->vruntime = max(p->vruntime, min_vruntime())\n");
    printf("=== t5 done ===\n");
    exit(0);
}
