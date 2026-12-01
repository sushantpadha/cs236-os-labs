#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUFFER_SIZE 1024

int main() {
    char buffer[BUFFER_SIZE];

    while (1) {
        printf("$ ");
        fflush(stdout);

        // TODO: read input from stdin into buffer
        long bytes_read = -1;
        bytes_read = read(0, &buffer, BUFFER_SIZE);
        if (bytes_read <= 0) break;

        if (buffer[0] == '\n') {break;}

        buffer[bytes_read - 1] = '\0';
        char* args[] = {buffer, NULL};

        char split[1024][BUFFER_SIZE];

        int j = 0, k =0;e
        int escape = 0;

        for(int i = 0; i < bytes_read; i++) {
            if (buffer[i] == '\\') {escape=1; continue;}
            if ((escape==0) && (buffer[i] == ' ')) {
                split[j][++k] = 0;
                k = 0;
                j++; escape=0;
            }
            escape = 0;

            split[j][k] = buffer[i];
            k++;
        }

        split[j][++k] = 0;
        split[++j][0] = 0;

        // TODO: fork to create a child process
        int pid = fork();
        if (pid < 0) {
            perror("fork failed");
            continue;
        }

        if (pid == 0) {
            // TODO: in the child process, execute the command in buffer
            printf("executing: %s\n", split[1]);
            int res = execvp(split[0], split);
            if (res == -1) {
                perror("exec failed");
                exit(1);
            }
        } else
            wait(NULL);
    }

    printf("\nExiting shell...\n");
    return 0;
}
