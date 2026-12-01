// p1a.c
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main() {
  int fd[2]; // fd[0] -> read end, fd[1] -> write end
  char buffer[100];
  char *message = "Hello World";

  // 1. Create the pipe using pipe()
  if (pipe(fd) < 0) {
    printf('Error\n');
    exit(1);
  }

  // 2. Write a message to the write end of the pipe
  const int N = 15;
  if (write(fd[1], message, N) <= 0) {
    printf('Error\n');
    exit(1);
  }

  // 3. Read the message from the read end of the pipe
  if (read(fd[0], &buffer, N) <= 0) {
    printf('Error\n');
    exit(1);
  }

  // 4. Print the message read from the pipe
  printf("%s\n", buffer);

  // 5. Close both ends of the pipe
  close(fd[0]);
  close(fd[1]);

  return 0;
}
