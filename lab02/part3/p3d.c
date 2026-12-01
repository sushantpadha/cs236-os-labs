#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

// void handler(int sig, siginfo_t *info, void *ctx) {
void handler(int sig) {
    siginfo_t inf = {0};
    printf("caught dead child process\n");

    while (waitid(P_ALL, 0, &inf, WEXITED | WNOHANG) == 0) {
        if (inf.si_pid == 0) break;

        if (inf.si_code == CLD_EXITED) {
            printf("PID %d exited, code=%d\n",
                   inf.si_pid, inf.si_status);
        } else if (inf.si_code == CLD_KILLED) {
            printf("PID %d killed by signal %d\n",
                   inf.si_pid, inf.si_status);
        }

        printf("utime=%ld stime=%ld\n", inf.si_utime, inf.si_stime);
        // printf("utime=%ld stime=%ld\n", info->si_utime, info->si_stime);
        inf = (siginfo_t){0};
    }
}

int main() {
    struct sigaction sa = {0};
    // sa.sa_sigaction = handler;
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    // sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sa.sa_flags = SA_RESTART;

    sigaction(SIGCHLD, &sa, NULL);

    for (int i = 0; i < 2; i++) {
        if (fork() == 0) {
            for(int j = 0; j < ((3LL << 27) << (i+1)); j++) {
                i++; i--;
            }
            return i;
        }
    }

    while (1) pause();
}
