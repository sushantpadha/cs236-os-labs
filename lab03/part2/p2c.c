#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

void handler(int sig, siginfo_t *info, void *ucontext)
{
  siginfo_t inf = {0};
  if (waitid(P_ALL, 0, &inf, WEXITED|WNOHANG) == 0) {
    dprintf(STDOUT_FILENO, "User Ticks: %ld\nSystem Ticks: %ld\nExit Code: %d\n", 
                (long)inf.si_utime, 
                (long)inf.si_stime, 
                inf.si_status);
  }
//   int p =  wait(NULL);
//   printf("\nuser: %ld\nsystem: %ld\ncode: %d\n", info->si_utime, info->si_stime, info->si_status);
  _exit(0);
}

int main(int argc, char *argv[]) {
  if (argc < 2) { printf("bad usage\n"); exit(1); }

  pid_t p = fork();

  if (p>0) {
    // printf("A child is born!\n");
    struct sigaction act = {0};
    act.sa_sigaction = &handler;
    act.sa_flags |= SA_SIGINFO;
    sigaction(SIGCHLD, &act, NULL);
    while(1) pause();
  }
  else {
    execvp(argv[1], &argv[1]);
    _exit(1);
  }

  return 0;
}
