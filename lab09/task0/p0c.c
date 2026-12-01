#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int total = 0;
pthread_mutex_t m; // or use PTHREAD_MUTEX_INITIALIZER

void* increment(void *arg) {
    for (int i = 0; i < 1000000; i++) {
        pthread_mutex_lock(&m);
        total += *(int *)arg;
        pthread_mutex_unlock(&m);
    }
    int * ptr = (int*)malloc(sizeof(int));
    *ptr = 1000000 * (*(int*)arg);
    return (void*)ptr;
}

int main() {
    pthread_t tids[4];
    int * args = (int*)malloc(4 * sizeof(int));

    pthread_mutex_init(&m, NULL);
    
    for(int i = 0; i < 4; ++i) {
        args[i] = (i+1);
        int rc = pthread_create(&tids[i], NULL, increment, (void *)(args + i));
        if (rc != 0)
            perror("pthread_craete fail");
    }

    for(int i = 0; i < 4; ++i) {
        void * retval;
        pthread_join(tids[i], &retval);
        printf("Thread %ld incremented total by %d\n", tids[i], *((int *)(retval)));
        free(retval);
    }
    printf("Total: %d\n", total);
    free(args);

    pthread_mutex_destroy(&m);
    return 0;
}