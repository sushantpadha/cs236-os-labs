#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int pipe1[2]; // Parent -> Child
  int pipe2[2]; // Child -> Parent
  pid_t pid;
  char buffer[20];

  // 1. Initialize both pipes
  int suc;
  suc += pipe(pipe1);
  suc += pipe(pipe2);
  if (suc < 0) { exit(1); }

  pid = fork();

  const int N = 6;

  if (pid > 0) {
    // PARENT PROCESS
    close(pipe1[0]);
    close(pipe2[1]);
    // 2. Write "Ping" to pipe1
    write(pipe1[1], "Ping", N);
    close(pipe1[1]);
    // 6. Read response from pipe2
    while( read(pipe2[0], &buffer, 20) );
    close(pipe2[0]);
    // 7. Print "[PID=process_id, PPID=parent_process_id] Parent received: ..." and close remaining ends
    printf("[PID=%d, PPID=%d] Parent received: %s\n", getpid(), getppid(), buffer);
  } else {
    // CHILD PROCESS
    close(pipe1[1]);
    close(pipe2[0]);
    // 3. Read "Ping" from pipe1
    while( read(pipe1[0], &buffer, 20) );
    close(pipe1[0]);
    // 4. Print "[PID=process_id, PPID=parent_process_id] Child received: ..."
    printf("[PID=%d, PPID=%d] Child received: %s\n", getpid(), getppid(), buffer);
    // 5. Write "Pong" to pipe2 and close remaining ends
    write(pipe2[1], "Pong", N);
    close(pipe2[1]);
    
  }

  return 0;
}
