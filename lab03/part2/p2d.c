#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void handler(int sig) {
  printf("Nooooooooooooooooooooooooooo... I have been %d\n", getpid());
  _exit(1);
}

int main(int argc, char *argv[]) {
  printf("Heyyy\n");

  signal(SIGINT, &handler);
  int p = fork();
  
  if (p==0) {
    sleep(1);
    printf("Going to the dark side...\n");
    setpgid(getpid(), 0);
  }
  
  while(1);

  return 0;
}
