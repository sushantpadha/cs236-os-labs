#include <stdio.h>
#include <unistd.h>

int main() {
    // TODO: fork and complete if-else (copy from p3b.c)
    pid_t pid = fork();
    if (pid < 0) {
        printf("fork failed\n");
        return 1;
    } else if (pid == 0) {  // Child
        // TODO: print (copy from p3b.c)
        printf("Child: %d | PPID: %d\n", getpid(), getppid());

        // TODO: sleep for 5 secs using sleep syscall
        printf("Sleeping...\n");
        sleep(5);
    } else {  // Parent
        // TODO: wait for user input before waiting for child
        // printf("Parent: %d | Waiting\n", getpid()); 
        getchar();
        
        // TODO: wait for child to terminate using wait syscall
        wait(NULL);

        // TODO: print (copy from p3b.c)
        printf("Parent: %d | Child PID: %d\n", getpid(), pid);
    }

    return 0;
}
