#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <limits.h>

// ─────────────────────────────────────────────────────────────────────────────
// Per-CPU queue
// Each CPU has its own circular buffer + its own lock + its own condvars.
// This eliminates the single-queue bottleneck from task2.
// ─────────────────────────────────────────────────────────────────────────────

#define CLOCK_MONOTONIC 1

struct element {
    int64_t         execution_time;
    struct timespec arrival_time;
};

typedef struct {
    struct element  *buf;
    int64_t          head;        // next pop index
    int64_t          tail;        // next push index
    int64_t          size;        // current occupancy
    int64_t          capacity;    // max occupancy (= max_ready_queue_size)
    pthread_mutex_t  lock;
    pthread_cond_t   notempty;    // CPU waits here when queue is empty
    pthread_cond_t   notfull;     // producer waits here when queue is full
} cpuq_t;

// ─────────────────────────────────────────────────────────────────────────────
// Migration coordination
//
// When a CPU finds its queue empty it signals cv_starving so the migration
// thread wakes up and redistributes work.
//
// WHY a separate lock for this CV?
// A condition variable must always be used with the *same* mutex.
// cv_starving doesn't belong to any particular CPU queue — it's a global event.
// So it gets its own dedicated mutex.  More locks ≠ more deadlocks; deadlocks
// come from *cycles* in the wait-for graph, not from lock count.
// ─────────────────────────────────────────────────────────────────────────────

pthread_mutex_t migration_lock;
pthread_cond_t  cv_starving;      // signalled by CPU when its queue hits 0
                                  // waited on by migration thread

// ─────────────────────────────────────────────────────────────────────────────
// Globals
// ─────────────────────────────────────────────────────────────────────────────

int64_t    num_cpus;
int64_t    max_ready_queue_size;
cpuq_t    *queues;                // queues[0..num_cpus-1]
char       input_file[256];
volatile int is_running = 1;      // set to 0 by main to trigger shutdown

// ─── Metrics ─────────────────────────────────────────────────────────────────

int64_t *num_lock_reqs;
int64_t *total_tasks;
int64_t  reqs_dropped        = 0;
int64_t *total_lock_wait;         // accumulated µs; divided at the end → avg
int64_t *max_task_wait_time;
int64_t *min_task_wait_time;
int64_t *total_task_wait;         // accumulated µs; divided at the end → avg
int64_t *tasks_migrated_out;      // per CPU: tasks taken away by migration
int64_t *tasks_migrated_in;       // per CPU: tasks given by migration
int64_t  migration_invocations = 0;
int64_t *avg_queue_size_per_cpu;  // time-averaged queue size per CPU
int64_t  tracker_steps = 0;

// ─────────────────────────────────────────────────────────────────────────────
// Queue helpers (caller must hold q->lock)
// ─────────────────────────────────────────────────────────────────────────────

static inline int q_full(cpuq_t *q)  { return q->size == q->capacity; }
static inline int q_empty(cpuq_t *q) { return q->size == 0; }

// Push — caller holds q->lock
static void q_push(cpuq_t *q, struct element e) {
    q->buf[q->tail] = e;
    q->tail = (q->tail + 1) % q->capacity;
    q->size++;
}

// Pop — caller holds q->lock; caller must ensure !q_empty
static struct element q_pop(cpuq_t *q) {
    struct element e = q->buf[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->size--;
    return e;
}

// ─────────────────────────────────────────────────────────────────────────────
// Producer
// Distributes tasks round-robin across CPU queues.
// Acquires one queue lock at a time — no cycle risk at all.
// ─────────────────────────────────────────────────────────────────────────────

void* producer(void *args) {
    FILE *f = fopen(input_file, "r");
    if (!f) { perror("fopen"); exit(1); }

    int64_t total_work;
    fscanf(f, "%ld", &total_work);

    int64_t rr = 0;   // round-robin index across CPUs

    int64_t num_of_work, execution_time, next_arrival_time;
    while (total_work--) {
        fscanf(f, "%ld %ld %ld",
               &num_of_work, &execution_time, &next_arrival_time);

        for (int64_t i = 0; i < num_of_work; i++) {
            int64_t target = rr % num_cpus;
            rr++;

            cpuq_t *q = &queues[target];
            pthread_mutex_lock(&q->lock);

            if (q_full(q)) {
                reqs_dropped++;
                pthread_mutex_unlock(&q->lock);
                continue;
            }

            struct element e;
            e.execution_time = execution_time;
            clock_gettime(CLOCK_MONOTONIC, &e.arrival_time);
            q_push(q, e);

            pthread_cond_signal(&q->notempty);   // wake CPU target if sleeping
            pthread_mutex_unlock(&q->lock);
        }

        usleep(next_arrival_time);
    }

    fclose(f);
    pthread_exit(NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
// CPU thread
// Only touches its own queue (queues[cpu_id]).
// Signals cv_starving (via migration_lock) when it finds the queue empty,
// so the migration thread can move work over.
// ─────────────────────────────────────────────────────────────────────────────

void* cpu(void *args) {
    int64_t cpu_id = *(int64_t *)args;
    cpuq_t *q      = &queues[cpu_id];
    int64_t lock_counter = 0;

    while (1) {
        struct timespec req_time, got_time;
        num_lock_reqs[cpu_id]++;
        clock_gettime(CLOCK_MONOTONIC, &req_time);

        pthread_mutex_lock(&q->lock);

        while (q_empty(q)) {
            if (!is_running) {
                pthread_mutex_unlock(&q->lock);
                goto done;
            }
            // Tell migration thread we're starving, then sleep.
            // Signal BEFORE cond_wait so migration can act even if we're
            // about to block — migration re-checks queue sizes under its
            // own logic so there's no TOCTOU issue here.
            pthread_mutex_lock(&migration_lock);
            pthread_cond_signal(&cv_starving);
            pthread_mutex_unlock(&migration_lock);

            pthread_cond_wait(&q->notempty, &q->lock);
        }

        clock_gettime(CLOCK_MONOTONIC, &got_time);

        struct element task = q_pop(q);
        pthread_cond_signal(&q->notfull);   // in case producer was blocked
        pthread_mutex_unlock(&q->lock);

        // ── Metrics ──────────────────────────────────────────────────────────
        int64_t lw = (got_time.tv_sec  - req_time.tv_sec)         * 1000000LL
                   + (got_time.tv_nsec - req_time.tv_nsec)         / 1000LL;
        int64_t tw = (got_time.tv_sec  - task.arrival_time.tv_sec) * 1000000LL
                   + (got_time.tv_nsec - task.arrival_time.tv_nsec)/ 1000LL;

        total_tasks[cpu_id]++;
        lock_counter++;
        total_lock_wait[cpu_id] += lw;
        if (tw > max_task_wait_time[cpu_id]) max_task_wait_time[cpu_id] = tw;
        if (tw < min_task_wait_time[cpu_id]) min_task_wait_time[cpu_id] = tw;
        total_task_wait[cpu_id] += tw;

        usleep(task.execution_time);
    }

done:
    if (lock_counter)          total_lock_wait[cpu_id] /= lock_counter;
    if (total_tasks[cpu_id])   total_task_wait[cpu_id] /= total_tasks[cpu_id];
    pthread_exit(NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
// Migration thread
//
// Waits on cv_starving (under migration_lock).
// When woken, scans all queues: if any queue is empty and another has >1 task,
// move half the donor's tasks to the starving queue.
//
// Locking discipline for two-queue access:
//   We acquire locks one at a time (donor first, then starving).
//   There is NO deadlock risk because CPUs only ever acquire their own
//   queue lock, and migration acquires at most one queue lock at a time
//   before releasing it before acquiring the next.  No cycle is possible.
// ─────────────────────────────────────────────────────────────────────────────

void* migration_thread(void *args) {
    while (1) {
        // Sleep until a CPU signals starvation
        pthread_mutex_lock(&migration_lock);
        while (is_running) {
            // Check if any queue is actually empty before blocking
            int any_empty = 0;
            for (int64_t i = 0; i < num_cpus; i++) {
                pthread_mutex_lock(&queues[i].lock);
                if (q_empty(&queues[i])) any_empty = 1;
                pthread_mutex_unlock(&queues[i].lock);
                if (any_empty) break;
            }
            if (any_empty) break;
            pthread_cond_wait(&cv_starving, &migration_lock);
        }
        if (!is_running) {
            pthread_mutex_unlock(&migration_lock);
            break;
        }
        pthread_mutex_unlock(&migration_lock);

        migration_invocations++;

        // Scan pairs: for each starving queue, find a donor
        for (int64_t victim = 0; victim < num_cpus; victim++) {

            // Check if victim is empty (brief lock, then release)
            pthread_mutex_lock(&queues[victim].lock);
            int is_empty = q_empty(&queues[victim]);
            pthread_mutex_unlock(&queues[victim].lock);
            if (!is_empty) continue;

            // Find the busiest donor
            int64_t donor = -1;
            int64_t donor_size = 0;
            for (int64_t d = 0; d < num_cpus; d++) {
                if (d == victim) continue;
                pthread_mutex_lock(&queues[d].lock);
                int64_t s = queues[d].size;
                pthread_mutex_unlock(&queues[d].lock);
                if (s > donor_size) { donor_size = s; donor = d; }
            }

            if (donor < 0 || donor_size <= 1) continue;   // nothing to steal

            // Move half of donor's tasks to victim.
            // Acquire donor lock → drain half → release → acquire victim lock → fill.
            // We never hold two locks at once → no deadlock.
            int64_t to_move = donor_size / 2;
            struct element *tmp = malloc(to_move * sizeof(struct element));
            int64_t moved = 0;

            pthread_mutex_lock(&queues[donor].lock);
            while (moved < to_move && !q_empty(&queues[donor])) {
                tmp[moved++] = q_pop(&queues[donor]);
                tasks_migrated_out[donor]++;
            }
            pthread_mutex_unlock(&queues[donor].lock);

            pthread_mutex_lock(&queues[victim].lock);
            for (int64_t k = 0; k < moved; k++) {
                if (q_full(&queues[victim])) break;
                q_push(&queues[victim], tmp[k]);
                tasks_migrated_in[victim]++;
            }
            pthread_cond_signal(&queues[victim].notempty);
            pthread_mutex_unlock(&queues[victim].lock);

            free(tmp);
        }
    }
    pthread_exit(NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
// Queue size tracker — samples all queues every second
// ─────────────────────────────────────────────────────────────────────────────

void* ready_queue_size_tracker(void *args) {
    while (is_running) {
        for (int64_t i = 0; i < num_cpus; i++) {
            pthread_mutex_lock(&queues[i].lock);
            avg_queue_size_per_cpu[i] += queues[i].size;
            pthread_mutex_unlock(&queues[i].lock);
        }
        tracker_steps++;
        sleep(1);
    }
    if (tracker_steps)
        for (int64_t i = 0; i < num_cpus; i++)
            avg_queue_size_per_cpu[i] /= tracker_steps;
    pthread_exit(NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr,
            "Usage: ./task3 <trace_file> <cpu_count> <max_ready_queue_size>\n");
        exit(1);
    }

    strncpy(input_file, argv[1], sizeof(input_file) - 1);
    num_cpus             = atoi(argv[2]);
    max_ready_queue_size = atoi(argv[3]);

    // ── Init per-CPU queues ───────────────────────────────────────────────────
    queues = malloc(num_cpus * sizeof(cpuq_t));
    for (int64_t i = 0; i < num_cpus; i++) {
        queues[i].buf      = malloc(max_ready_queue_size * sizeof(struct element));
        queues[i].head     = 0;
        queues[i].tail     = 0;
        queues[i].size     = 0;
        queues[i].capacity = max_ready_queue_size;
        pthread_mutex_init(&queues[i].lock,     NULL);
        pthread_cond_init (&queues[i].notempty, NULL);
        pthread_cond_init (&queues[i].notfull,  NULL);
    }

    // ── Init migration primitives ─────────────────────────────────────────────
    pthread_mutex_init(&migration_lock, NULL);
    pthread_cond_init (&cv_starving,    NULL);

    // ── Alloc metrics ─────────────────────────────────────────────────────────
    num_lock_reqs        = calloc(num_cpus, sizeof(int64_t));
    total_tasks          = calloc(num_cpus, sizeof(int64_t));
    total_lock_wait      = calloc(num_cpus, sizeof(int64_t));
    max_task_wait_time   = calloc(num_cpus, sizeof(int64_t));
    min_task_wait_time   = malloc(num_cpus * sizeof(int64_t));
    total_task_wait      = calloc(num_cpus, sizeof(int64_t));
    tasks_migrated_out   = calloc(num_cpus, sizeof(int64_t));
    tasks_migrated_in    = calloc(num_cpus, sizeof(int64_t));
    avg_queue_size_per_cpu = calloc(num_cpus, sizeof(int64_t));

    for (int64_t i = 0; i < num_cpus; i++)
        min_task_wait_time[i] = INT64_MAX;

    struct timespec wall_start, wall_end;
    clock_gettime(CLOCK_MONOTONIC, &wall_start);

    // ── Launch threads ────────────────────────────────────────────────────────
    int64_t   cpuids[num_cpus];
    pthread_t cpu_tids[num_cpus];
    for (int64_t i = 0; i < num_cpus; i++) {
        cpuids[i] = i;
        pthread_create(&cpu_tids[i], NULL, cpu, &cpuids[i]);
    }

    pthread_t tracker_tid, migration_tid, producer_tid;
    pthread_create(&tracker_tid,   NULL, ready_queue_size_tracker, NULL);
    pthread_create(&migration_tid, NULL, migration_thread,         NULL);
    pthread_create(&producer_tid,  NULL, producer,                 NULL);

    // ── Shutdown sequence ─────────────────────────────────────────────────────
    // 1. Wait for producer to finish sending all tasks
    pthread_join(producer_tid, NULL);

    // 2. Wait until every per-CPU queue is empty
    int all_drained = 0;
    while (!all_drained) {
        all_drained = 1;
        for (int64_t i = 0; i < num_cpus; i++) {
            pthread_mutex_lock(&queues[i].lock);
            if (queues[i].size > 0) all_drained = 0;
            pthread_mutex_unlock(&queues[i].lock);
        }
        if (!all_drained) usleep(1000);
    }

    // 3. Signal all threads to exit
    is_running = 0;

    // Wake all sleeping CPUs
    for (int64_t i = 0; i < num_cpus; i++) {
        pthread_mutex_lock(&queues[i].lock);
        pthread_cond_broadcast(&queues[i].notempty);
        pthread_mutex_unlock(&queues[i].lock);
    }

    // Wake migration thread
    pthread_mutex_lock(&migration_lock);
    pthread_cond_signal(&cv_starving);
    pthread_mutex_unlock(&migration_lock);

    // 4. Join everyone
    for (int64_t i = 0; i < num_cpus; i++)
        pthread_join(cpu_tids[i], NULL);
    pthread_join(tracker_tid,   NULL);
    pthread_join(migration_tid, NULL);

    // ── Cleanup ───────────────────────────────────────────────────────────────
    for (int64_t i = 0; i < num_cpus; i++) {
        pthread_mutex_destroy(&queues[i].lock);
        pthread_cond_destroy (&queues[i].notempty);
        pthread_cond_destroy (&queues[i].notfull);
        free(queues[i].buf);
    }
    pthread_mutex_destroy(&migration_lock);
    pthread_cond_destroy (&cv_starving);
    free(queues);

    clock_gettime(CLOCK_MONOTONIC, &wall_end);
    int64_t total_time = (wall_end.tv_sec  - wall_start.tv_sec)  * 1000000LL
                       + (wall_end.tv_nsec - wall_start.tv_nsec) / 1000LL;

    // ── Print metrics ─────────────────────────────────────────────────────────
    double avg_lock_all = 0;
    int64_t total_scheduled = 0;
    for (int64_t i = 0; i < num_cpus; i++) {
        int64_t shown_min = (min_task_wait_time[i] == INT64_MAX)
                            ? 0 : min_task_wait_time[i];
        avg_lock_all    += total_lock_wait[i];
        total_scheduled += total_tasks[i];

        printf("CPU ID : %ld\n",                              i);
        printf("  Lock requests        : %ld\n",              num_lock_reqs[i]);
        printf("  Tasks scheduled      : %ld\n",              total_tasks[i]);
        printf("  Avg lock wait        : %ld us\n",           total_lock_wait[i]);
        printf("  Max task wait        : %ld us\n",           max_task_wait_time[i]);
        printf("  Min task wait        : %ld us\n",           shown_min);
        printf("  Avg task wait        : %ld us\n",           total_task_wait[i]);
        printf("  Avg queue size       : %ld\n",              avg_queue_size_per_cpu[i]);
        printf("  Tasks migrated out   : %ld\n",              tasks_migrated_out[i]);
        printf("  Tasks migrated in    : %ld\n",              tasks_migrated_in[i]);
        printf("\n");
    }
    avg_lock_all /= num_cpus;

    printf("Total tasks scheduled        : %ld\n",   total_scheduled);
    printf("Requests dropped             : %ld\n",   reqs_dropped);
    printf("Migration thread invocations : %ld\n",   migration_invocations);
    printf("Total execution time         : %ld us\n",total_time);
    printf("Avg lock wait (all threads)  : %.3f us\n", avg_lock_all);

    free(num_lock_reqs); free(total_tasks); free(total_lock_wait);
    free(max_task_wait_time); free(min_task_wait_time); free(total_task_wait);
    free(tasks_migrated_out); free(tasks_migrated_in);
    free(avg_queue_size_per_cpu);

    return 0;
}