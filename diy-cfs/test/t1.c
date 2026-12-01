// t1.c — Question 3 checkpoint
// Tests that two equal-weight processes interleave.
// With correct CFS (equal weights), this should look identical to round-robin.
// If you see all parent ticks then all child ticks, the scheduler is broken.
//
// Add to Makefile UPROGS: $U/_t1

#include "kernel/types.h"
#include "user/user.h"

int main(void)
{
    printf("=== t1: basic interleaving (equal weight) ===\n");

    int pid = fork();
    if (pid < 0) {
        printf("fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // child
        for (int i = 0; i < 6; i++) {
            printf("child  tick %d\n", i);
            sleep(10);
        }
        exit(0);
    } else {
        // parent
        for (int i = 0; i < 6; i++) {
            printf("parent tick %d\n", i);
            sleep(10);
        }
        wait(0);
    }

    printf("=== t1 done ===\n");
    exit(0);
}
