#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

int main() {
  int p1_to_p2[2]; // Pipe: Parent -> Child 1
  int p2_to_p3[2]; // Pipe: Child 1 -> Child 2
  int p3_to_p1[2]; // Pipe: Child 2 -> Parent

  const int N = 1024;
  char buffer[N];

  pid_t pid1, pid2;
  int num;

  // 1. take num input from command line
  printf("What's in the boooooxxxxxx?: ");
  scanf("%d", &num);

  // 2. Create all three pipes
  pipe(p1_to_p2); pipe(p2_to_p3); pipe(p3_to_p1);

  // 3. Create first child process (Child 1)
  pid_t adam = fork();
  if (adam == 0) {
    close(p1_to_p2[1]); close(p2_to_p3[0]); close(p3_to_p1[0]); close(p3_to_p1[1]);
    read(p1_to_p2[0], buffer, N);
    close(p1_to_p2[0]);
    int n = atoi(buffer);
      printf("Child 1 received: %d\n", n);
    n *= 2;
    memset(buffer, 0, N);
    sprintf(buffer, "%d", n);
    write(p2_to_p3[1], buffer, N);
    close(p2_to_p3[1]);

    return 0;
  }
  close(p1_to_p2[0]); close(p2_to_p3[1]);

  // 4. Create second child process (Child 2)
  pid_t eve = fork();
  if (eve == 0) {
    close(p1_to_p2[1]); close(p3_to_p1[0]);
    read(p2_to_p3[0], buffer, N);
    close(p2_to_p3[0]);
    int n = atoi(buffer);
      printf("Child 2 received: %d\n", n);
    n *= 2;
    memset(buffer, 0, N);
    sprintf(buffer, "%d", n);
    write(p3_to_p1[1], buffer, N);
    close(p3_to_p1[1]);
  
    return 0;
  }

  // ---- Parent Process (Process 1) ----
  // - Send integer to Child 1
  // - Read final result from Child 2
  // - Print the result
  close(p2_to_p3[0]); close(p3_to_p1[1]);
  memset(buffer, 0, N);
  sprintf(buffer, "%d", num);
  write( p1_to_p2[1], buffer, N);
  close(p1_to_p2[1]);
  
  read( p3_to_p1[0], buffer, N);
  close(p3_to_p1[0]);

  int n = atoi(buffer);
  printf("Parent received: %d\n", n);

  return 0;
}
