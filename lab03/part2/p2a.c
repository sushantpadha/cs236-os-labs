#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void handler(int sig) {
  printf("Nooooooooooooooooooooooooooo... I have been %d\n", getpid());
  exit(-67);
}

int main(int argc, char *argv[]) {
  
  printf("Heyyy\n");

  signal(SIGINT, &handler);

  while(1);

  return 0;
}
