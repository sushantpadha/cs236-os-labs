#include <stdio.h>
#include <unistd.h>

int main() {
    int pid = getpid();
    int ppid = getppid();

    printf("Process ID (PID): %d\n", pid);
    printf("Parent Process ID (PPID): %d\n", ppid);

    printf("Press Enter to continue...\n");
    getchar();

    printf("Running infinite loop. Press Ctrl+C to exit...\n");
    while(1) {}

    return 0;
}
