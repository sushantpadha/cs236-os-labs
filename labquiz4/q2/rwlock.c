#include "rwlock.h"

void InitalizeReadWriteLock(struct read_write_lock * rw)
{
    rw->use_count     = 0;
    rw->writing       = 0;
    rw->rdr_waiting   = 0;
    pthread_mutex_init( &rw->wt_mtx, NULL ); // ! assuming dont have to handle failure
    pthread_mutex_init( &rw->wr_mtx, NULL ); // ! assuming dont have to handle failure
    pthread_mutex_init( &rw->rd_mtx, NULL ); // ! assuming dont have to handle failure
    pthread_cond_init( &rw->can_wr, NULL ); // ! assuming dont have to handle failure
    pthread_cond_init( &rw->can_rd, NULL ); // ! assuming dont have to handle failure
    pthread_cond_init( &rw->did_rd, NULL ); // ! assuming dont have to handle failure
}

void ReaderLock(struct read_write_lock * rw)
{
    // ! atomic increment
    pthread_mutex_lock(&rw->wt_mtx);
    rw->rdr_waiting++;
    pthread_mutex_unlock(&rw->wt_mtx);
    
    // ! atomically wait on writing=0 @ can_rd
    // ! and inc usecunt if held
    pthread_mutex_lock(&rw->rd_mtx);
    while (rw->writing > 0) {
        pthread_cond_wait(&rw->can_rd, &rw->rd_mtx);
    }
    rw->use_count++;
    pthread_mutex_unlock(&rw->rd_mtx);
 
    // ! atomic decrement and signal if goes to 0
    pthread_mutex_lock(&rw->wt_mtx);
    rw->rdr_waiting--;
    if (rw->rdr_waiting == 0) pthread_cond_signal(&rw->did_rd);
    pthread_mutex_unlock(&rw->wt_mtx);
}

void ReaderUnlock(struct read_write_lock * rw)
{
    // ! atomic decrement and wake up writers
    pthread_mutex_lock(&rw->rd_mtx);
    rw->use_count--;
    if (rw->use_count == 0) pthread_cond_signal(&rw->can_wr);
    pthread_mutex_unlock(&rw->rd_mtx);

    // ! for safety wake up sleeping readers
    pthread_mutex_lock(&rw->rd_mtx);
    pthread_cond_broadcast(&rw->can_rd);
    pthread_mutex_unlock(&rw->rd_mtx);
}

void WriterLock(struct read_write_lock * rw)
{
    // ! wait on usecnt=0 @ can_wr
    // ! atomically set writing=1 AND usecnt=1
    // ! to prevent both readers and writers from proceeding futher
    pthread_mutex_lock(&rw->rd_mtx);
    while (rw->use_count > 0) {
        pthread_cond_wait(&rw->can_wr, &rw->rd_mtx);
    }
    rw->use_count++;
    rw->writing = 1;
    pthread_mutex_unlock(&rw->rd_mtx);
}

void WriterUnlock(struct read_write_lock * rw)
{
    // ! atomically reset writing and wakeup readers
    // printf("[writer out] %d %d %d\n", rw->use_count, rw->writing, rw->rdr_waiting);
    pthread_mutex_lock(&rw->rd_mtx);
    rw->writing = 0;
    pthread_cond_broadcast(&rw->can_rd);
    pthread_mutex_unlock(&rw->rd_mtx);

    // ! block till all readers enter CS
    pthread_mutex_lock(&rw->wt_mtx);
    while (rw->rdr_waiting > 0) {
        pthread_cond_wait(&rw->did_rd, &rw->wt_mtx);
    }
    pthread_mutex_unlock(&rw->wt_mtx);
    
    // ! atomically reset count and wakeup writers
    pthread_mutex_lock(&rw->rd_mtx);
    rw->use_count--;
    pthread_cond_signal(&rw->can_wr);
    pthread_mutex_unlock(&rw->rd_mtx);
}
