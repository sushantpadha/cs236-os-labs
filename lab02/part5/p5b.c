#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Usage: ./%s <input_file> <output_file>\n", argv[0]);
        return 1;
    }

    int input_fd, output_fd;

    // TODO: open input fd
    ;

    // TODO: open output fd
    ;

    // TODO: fork a child process
    pid_t p = fork();
    if (p < 0) {  // fork failed
        perror("fork failed");
        return 1;
    } else if (p == 0) {  // Child
        close(0); close(1);
        // TODO: replace stdin with input_fd
        input_fd = open(argv[1], O_RDONLY);

        // TODO: replace stdout with output_fd
        output_fd = open(argv[2], O_WRONLY|O_CREAT|O_TRUNC, 0644);

        // TODO: exec cat
        execlp("cat", "cat", NULL);
        ;
    } else {  // Parent
        // TODO: wait for child to finish
        wait(NULL);
    }

    return 0;
}
