#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

void handler(int sig) {
  pid_t p;
  dprintf(1, "The reaper woke up...\n");

  while( (p = wait(NULL)) > 0 ) {
    dprintf(1, "> The reaper says it was %d...\n", p);
  }
  // _exit(0);
}

int main(int argc, char *argv[]) {

  printf("Father %d\n", getpid());
  signal(SIGCHLD, &handler);

  pid_t p = fork();

  if (p==0) {
    printf("Adam %d\n", getpid());
    sleep(2);
    _exit(0);
  }

  p = fork();

  if (p==0) {
    printf("Eve %d\n", getpid());
    sleep(2);
    _exit(0);
  }

  sleep(5);
  while(1) pause();

  return 0;
}
