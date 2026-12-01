#include <stdio.h>
#include <unistd.h>

#define N 1

int main() {
    char ch;

    char *buf = malloc(sizeof(char)*N);
    // TODO: complete the following syscalls
    // read from STDIN_FILENO
    // write to STDOUT_FILENO
    while (read(0, buf, N) > 0)
        if (write(1, buf, N) < 0) {
            perror("Error writing to stdout\n");
            return 1;
        }
    
    free(buf);

    return 0;
}
