#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>

volatile int total = 0;

void* increment(void *arg) {
    // TODO: Increment total by x for 1 million times, where x is the argument passed to the thread.
    for (int i = 0; i < 1000000; i++) {
        total += *(int *)arg;
    }
    // TODO: Return the total increment done by this thread (i.e., x * 1000000) as the thread's return value.
    int * ptr = (int*)malloc(sizeof(int));
    *ptr = 1000000 * (*(int*)arg);
    return (void*)ptr;
}

int main() {
    // TODO: Create threads to run increment function with arguments 1, 2, 3, and 4 respectively.
    pthread_t tids[4];
    int * args = (int*)malloc(4 * sizeof(int));
    
    for(int i = 0; i < 4; ++i) {
        args[i] = (i+1);
        int rc = pthread_create(&tids[i], NULL, increment, (void *)(args + i));
        if (rc != 0)
            perror("pthread_craete fail");
    }

    // TODO: Wait for all threads to finish and print the total value.

    for(int i = 0; i < 4; ++i) {
        void * retval;
        pthread_join(tids[i], &retval);
        printf("Thread %ld incremented total by %d\n", tids[i], *((int *)(retval)));
        free(retval);
    }
    printf("Total: %d\n", total);
    free(args);
    return 0;
}