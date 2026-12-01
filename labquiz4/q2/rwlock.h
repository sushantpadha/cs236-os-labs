#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_READERS 1000
#define MAX_WRITERS 1000

struct read_write_lock
{
    pthread_mutex_t wr_mtx;
    int use_count; // writers condn; make it 1 when writing asw
    pthread_cond_t can_wr;
    
    pthread_mutex_t rd_mtx;
    int writing; // readers condn
    pthread_cond_t can_rd;

    pthread_mutex_t wt_mtx; //
    int rdr_waiting;
    pthread_cond_t did_rd;
};

void InitalizeReadWriteLock(struct read_write_lock * rw);
void ReaderLock(struct read_write_lock * rw);
void ReaderUnlock(struct read_write_lock * rw);
void WriterLock(struct read_write_lock * rw);
void WriterUnlock(struct read_write_lock * rw);
