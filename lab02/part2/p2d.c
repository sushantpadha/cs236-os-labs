#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void check_fd(int fd) {
    if (fd < 0) {
        perror("File descriptor error");
        exit(1);
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Usage: ./%s <input_file> <output_file>\n", argv[0]);
        return 1;
    }

    int input_fd = -1;
    int output_fd = -1;
    int err;
    char ch;

    // TODO: open (copy from p2c.c)
    input_fd = open(argv[1], O_RDONLY);

    check_fd(input_fd);

    // TODO: replace stdin with input_fd
    err = dup2(input_fd, 0);

    // TODO: open (copy from p2c.c)
    output_fd = open(argv[2], O_CREAT | O_TRUNC | O_WRONLY, S_IRWXU);

    check_fd(output_fd);

    // TODO: replace stdout with output_fd
    err = dup2(output_fd, 1);

    // TODO: read, write (copy from p2a.c)
    while (read(0, &ch, 1) > 0) {
        if (write(1, &ch, 2) < 0) {
            perror("Error writing to stdout\n");
            return 1;
        }
    }

    // TODO: close (copy from p2c.c)
    close(input_fd); close(output_fd);

    return 0;
}
