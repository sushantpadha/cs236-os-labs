#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h> // most syscalls
#include <sys/wait.h> // waits
#include <fcntl.h> // file io
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_NUM_TOKENS 64
#define MAX_CMDS 16

int fgid = -1;

/*
 * Splits the command string by space and returns the array of tokens
 * You'd need to free the memory after using these tokens.
 *
 * @param line: the input string
 * @return the array of tokens
 */
char** tokenize(char* line) {
    int token_no = 0;
    char** tokens = (char**)malloc(MAX_NUM_TOKENS * sizeof(char*));
    char* token = strtok(line, " \n\t");

    while (token != NULL && token_no < MAX_NUM_TOKENS) {
        tokens[token_no] = (char*)malloc(strlen(token) + 1);
        strcpy(tokens[token_no++], token);
        token = strtok(NULL, " \n\t");
    }
    tokens[token_no] = NULL;

    return tokens;
}

void free_tokens(char **tokens) {
    for (int i=0; tokens[i]; i++) free(tokens[i]);
    free(tokens);
}

void sigint_handler(int sig) {
    if (fgid > 0)
        kill(-fgid, SIGINT);   
}

void reap_bg() {
    int st; pid_t p;
    while( (p = waitpid(-1, &st, WNOHANG)) > 0 ) {
        printf("background process terminated: %d (%d)\n", p, WEXITSTATUS(st));
    }
}

int is_background(char **tokens) {
    int n=0;
    while(tokens[n]) n++;
    if (n>0 && strcmp(tokens[n-1], "&")==0) {
        tokens[n-1] = NULL;
        return 1;
    }
    return 0;
}

int split(char ** tokens, const char * sep, char *** cmds) {
    int n=0;
    cmds[n++] = &tokens[0];
    for(int i = 0; tokens[i] != NULL; i++) {
        if (strcmp(tokens[i], sep) == 0) {
            cmds[n++] = &tokens[i+1];
            tokens[i] = NULL;
        }
    }
    return n;
}


void handle_redirection(char **cmd) {
    for (int i=0; cmd[i]; i++) {
        if (!strcmp(cmd[i], "<")) {
            int fd = open(cmd[i+1], O_RDONLY);
            dup2(fd, 0);
            close(fd);
            cmd[i] = NULL;
        }
        else if (!strcmp(cmd[i], ">")) {
            int fd = open(cmd[i+1], O_CREAT|O_WRONLY|O_TRUNC, 0644);
            dup2(fd, 1);
            close(fd);
            cmd[i] = NULL;
        }
        else if (!strcmp(cmd[i], ">>")) {
            int fd = open(cmd[i+1], O_CREAT|O_WRONLY|O_APPEND, 0644);
            dup2(fd, 1);
            close(fd);
            cmd[i] = NULL;
        }
    }
}


int execute_pipeline(char *** cmds, int n, int bg) {
    int fd[2];
    pid_t pids[n];

    int read_fd = STDIN_FILENO;

    for(int i = 0; i < n; i++) {
        if (i < n-1) {
            if (pipe(fd) < 0) {
                perror("pipe");
                exit(1);
            }
        }

        pid_t p = fork();
        if (p==0) {
            signal(SIGINT, SIG_DFL);

            if (read_fd != STDIN_FILENO) {
                dup2(read_fd, 0);
                close(read_fd);
            }

            // stdout only if not last command
            if (i < n-1) {
                dup2(fd[1], 1);
                close(fd[1]);
                close(fd[0]);
            }

            // pgid
            if (fgid == -1) setpgid(0,0);
            else setpgid(0, fgid);

            handle_redirection(&cmds[i][0]);

            // printf("Executing: ");
            // for(int j = 0; cmds[i][j]; j++) {
            //     dprintf(1, "%s ", cmds[i][j]);
            // }
            // printf("\n");

            execvp((char * const)(&cmds[i][0][0]), &cmds[i][0]);
            perror("exec");
            exit(1);
        }
        else {
            pids[i] = p;
            if (fgid==-1) fgid = p;
            setpgid(p, fgid);

            if (read_fd != STDIN_FILENO) {
                close(read_fd);
            }
            if (i < n-1) {
                close(fd[1]);
                read_fd = fd[0];
            }
        }
    }

    // somehow make last one write to stdout

    close(fd[0]); close(fd[1]);

    if (!bg) {
        int st, ok=1;
        for(int i = 0; i < n; i++) {
            waitpid(pids[i], &st, 0);
            if (WIFEXITED(st)) {
                if (WEXITSTATUS(st) > 0) {
                    printf("fg process %d exited with status %d\n", pids[i], WEXITSTATUS(st));
                    ok=0;
                }
            }
        }
        if (!ok) return -1;
    } else {
        printf("background process started. pid = %d\n", fgid);
        return 1;
    }
}

int main(int argc, char* argv[]) {
    char line[MAX_INPUT_SIZE];
    char** tokens;
    int i;

    signal(SIGINT, &sigint_handler);

    while (1) {
        reap_bg();
        fgid = -1;

        bzero(line, sizeof(line)); // zero out
        printf("$ ");
        char* ret = fgets(line, sizeof(line), stdin);
        if (ret == NULL) return 0;

        tokens = tokenize(line);

        // ===============================================================================================
        
        if (tokens == NULL || tokens[0] == NULL) { free_tokens(tokens); continue; }

        // --- builtins ---
        if (strcmp(tokens[0], "cd") == 0) {
            const char* dir = (const char*) tokens[1];
            if (dir == NULL) { printf("Usage: cd <directory>\n"); continue; }
            if (chdir(dir) != 0) { printf("Invalid cd usage!\n"); continue; }
            continue;
        }
        if (strcmp(tokens[0], "exit") == 0) {
            // cleanup?
            break;
        }

        int bg = is_background(tokens);

        char **cmds[MAX_CMDS];

        int n = split(tokens, "|", cmds);
        if (n == 0) { free_tokens(tokens); continue; }

        // for (i = 0; tokens[i] != NULL; i++) {
        //     printf("DEBUG: found token '%s'\n", tokens[i]);
        // }
        // printf("DEBUG: found %d commands\n", n);
        // printf("DEBUG: bg mode=%s\n", (bg ? "true" : "false"));

        // break;

        if (execute_pipeline(cmds, n, bg) < 0) {
            free_tokens(tokens);
            continue;
        }

        // ===============================================================================================

        free_tokens(tokens);
    }
}
