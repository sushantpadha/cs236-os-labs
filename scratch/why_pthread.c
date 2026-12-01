#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
// 0x7ffff7fe5af0
void* increment(void *arg) { return NULL; }

int main() {
    pthread_t* t;
    pthread_t* t2;
    int x = 10;
#ifdef DO
    t2++;
#endif
    pthread_create(t, NULL, increment, (void*)&x);
    
    printf("t=%p, t2=%p\n", t, t2);
    printf("t=%p\n", t);
    
    pthread_join(*t, NULL);
    printf("ended\n");
    return 0;
}