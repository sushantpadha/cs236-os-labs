#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <assert.h>

int main(int argc, char** argv) {
    int N = (int)(argv[1][0] - '0');
    // printf("%d\n", N);
    long long st = 1;
    int child=0;
    
    for(int i = 0; i < N; i++) {
        pid_t p = fork();
        if (p > 0) {
            int ws;
            wait(&ws);
            st = 2LL * (long long)WEXITSTATUS(ws);
            if (child == 0) {
                printf("2^%ld = %ld\n", N, st);
                // assert(st == 0LL);
            }
            return st;
        } else {
            child=1;
        }
    }
    return st;
}