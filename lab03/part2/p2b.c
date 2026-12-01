#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void handler(int sig) {
  pid_t p = wait(NULL);
  printf("The reaper says it was %d...\n", p);
  exit(0);
}

int main(int argc, char *argv[]) {
  
  pid_t p = fork();

  if (p>0) {
    printf("A child is born!\n");
    signal(SIGCHLD, &handler);
    while(1);
  }
  else {
    sleep(3);
    printf("Bye bye from %d\n", getpid());
    exit(0);
  }

  return 0;
}
