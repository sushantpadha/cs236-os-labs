#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h> 
#include <unistd.h>
#include <time.h>
#include <stdint.h>

#define CLOCK_MONOTONIC 1

// Define all the required synchronization variables
pthread_mutex_t m;
pthread_cond_t  cv_notempty;   // signalled when an item is pushed
pthread_cond_t  cv_notfull;    // signalled when an item is popped

struct element{
    int64_t execution_time;
    struct timespec arrival_time;
};

int64_t max_ready_queue_size;     // maximum size of the ready queue
int64_t push_queue_counter = 0;   // critical_variable
int64_t pop_queue_counter = 0;    // critical_variable
int64_t queue_size = 0;           // critical_variable
int64_t num_cpus;                 // Number of CPU threads
struct element *ready_queue;      // Ready queue
char input_file[100];             // Input file name for the producer
int64_t is_cpu_running = 1;       // Flag that tells the CPU threads to keep on running, change it to exit the CPU threads

// metrics to track
int64_t *num_lock_reqs;           // to keep track of the number of times each thread requesting for the lock
int64_t *total_tasks;             // to count the total number of tasks/work done by each thread
int64_t reqs_dropped = 0;         // to count the number of request drops by producer when ready queue is full
int64_t *avg_lock_wait_time;      // calculating the average time for which each thread has to wait to get the lock
int64_t *max_task_wait_time;      // maximum waiting time of task to get scheduled(among all tasks)
int64_t *min_task_wait_time;      // minimum waiting time of task to get scheduled(among all tasks)
int64_t *avg_task_wait_time;      // average waiting time of each thread to dequeue the task from ready queue
int64_t avg_ready_queue_size = 0; // Average size of the ready queue


// Add all synchronization variables that are required in the producer code, and variables to track the metrics
// TODO
void* producer(void* args) {
    FILE* taskfile = fopen(input_file, "r");
    if (taskfile == NULL) {
        perror("Failed to open the task file");
        exit(1);
    }
    
    int64_t total_work;
    fscanf(taskfile, "%ld", &total_work);
    
    int64_t num_of_work, execution_time, next_arrival_time;
    while(total_work--) {
        fscanf(taskfile, "%ld %ld %ld", &num_of_work, &execution_time, &next_arrival_time);
        
        for(int64_t i=0;i<num_of_work;i++) {
            pthread_mutex_lock(&m);

            // Drop the request if the queue is full
            if(queue_size == max_ready_queue_size) {
                reqs_dropped++;
                pthread_mutex_unlock(&m);
                continue;
            }
            
            // Add work to the queue
            ready_queue[push_queue_counter].execution_time = execution_time;
            queue_size++;

            clock_gettime(CLOCK_MONOTONIC, &ready_queue[push_queue_counter].arrival_time); 
            push_queue_counter = (push_queue_counter + 1) % max_ready_queue_size;

            // ! wake up workers
            pthread_cond_signal(&cv_notempty); // wake up 1
            pthread_mutex_unlock(&m);

            // ! update metrics
            //?

        }
        usleep(next_arrival_time);
    }
    pthread_exit(NULL);
}


// Write the CPU code along with all the synchronization variables
void* cpu(void* args) {
    int64_t cpu_id = *((int*)args);       // pass this argument from the main thread

    struct timespec start, end;

    int lock_counter = 0;

    while(is_cpu_running == 1) {
        struct timespec l_start, l_end;
        
        num_lock_reqs[cpu_id]++;
        
        pthread_mutex_lock(&m);
        clock_gettime(CLOCK_MONOTONIC, &l_start);
        while(queue_size == 0) {
            pthread_cond_wait(&cv_notempty, &m);
            if (is_cpu_running == 0) {
                pthread_mutex_unlock(&m);
                goto done;
            }
        }
        clock_gettime(CLOCK_MONOTONIC, &l_end);
        
        // we have lock
        struct element task = ready_queue[pop_queue_counter];
        pop_queue_counter = (pop_queue_counter + 1) % max_ready_queue_size;
        queue_size--;
        pthread_cond_broadcast(&cv_notfull);
        pthread_mutex_unlock(&m);
        
        int lock_time = (l_end.tv_sec - l_start.tv_sec) * 1000000 + (l_end.tv_nsec - l_start.tv_nsec) / 1000;
        int task_time = (l_end.tv_sec - task.arrival_time.tv_sec) * 1000000 + (l_end.tv_nsec - task.arrival_time.tv_nsec) / 1000;

        // metrics
        total_tasks[cpu_id]++;
        avg_lock_wait_time[cpu_id] += lock_time;
        lock_counter++;
        if (task_time > max_task_wait_time[cpu_id]) max_task_wait_time[cpu_id] = task_time;
        else if (task_time < min_task_wait_time[cpu_id]) min_task_wait_time[cpu_id] = task_time;
        avg_task_wait_time[cpu_id] += task_time;

        // sleep
        usleep(task.execution_time);

    }
done:
    if (lock_counter) avg_lock_wait_time[cpu_id] /= lock_counter;
    if (total_tasks[cpu_id]) avg_task_wait_time[cpu_id] /= total_tasks[cpu_id];

    pthread_exit(NULL);
}

// Write the code for tracking the ready queue after periodic intervals from this function (run as separate thread)
static unsigned long long read_queue_steps = 0;
void* ready_queue_size_tracker(void* args) {
    while (is_cpu_running == 1) {
        pthread_mutex_lock(&m);
        int64_t qs = queue_size;
        pthread_mutex_unlock(&m);

        avg_ready_queue_size += qs;
        max_ready_queue_size = (max_ready_queue_size> qs) ? max_ready_queue_size : qs;
        read_queue_steps++;
        sleep(1);
    }
    if (read_queue_steps) avg_ready_queue_size /= read_queue_steps;
    pthread_exit(NULL);
}

// Write the logic for starting all the threads in a proper order, and gracefully exiting all the threads to print the metrics at the end
// TODO
int main(int64_t argc, char* argv[]) {
    if (argc != 4) {
        perror("Execution syntax: ./task2 <file_name> <cpu_count> <max_ready_queue_size>");
        exit(0);
    }

    strcpy(input_file, argv[1]);
    max_ready_queue_size = atoi(argv[3]);
    num_cpus = atoi(argv[2]);
    ready_queue = malloc(max_ready_queue_size * sizeof(struct element));
    for(int64_t i=0; i<max_ready_queue_size; i++) ready_queue[i].execution_time = -1;

    num_lock_reqs = malloc(num_cpus * sizeof(int64_t));
    total_tasks=malloc(num_cpus * sizeof(int64_t));;
    avg_lock_wait_time = malloc(num_cpus * sizeof(int64_t));
    max_task_wait_time = malloc(num_cpus * sizeof(int64_t));
    min_task_wait_time = malloc(num_cpus * sizeof(int64_t));
    avg_task_wait_time = malloc(num_cpus * sizeof(int64_t));

    for(int64_t i=0; i<num_cpus; i++) {
        num_lock_reqs[i] = 0;
        total_tasks[i]=0;
        reqs_dropped=0;
        avg_lock_wait_time[i] = 0;
        max_task_wait_time[i] = 0;
        min_task_wait_time[i] = 100000;
        avg_task_wait_time[i] = 0;
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    int cpuids[num_cpus];
    pthread_t tids[num_cpus];
    for(int64_t i=0; i<num_cpus; i++) {
        cpuids[i] = i;
        int rc = pthread_create(&tids[i], NULL, cpu, (void *)(cpuids + i));
        if (rc != 0)
            perror("pthread_create fail");
    }

    pthread_t tracker_tid;
    int rc = pthread_create(&tracker_tid, NULL, ready_queue_size_tracker, NULL);
    if (rc != 0)
        perror("pthread_create fail");

    pthread_t producer_tid;
    rc = pthread_create(&producer_tid, NULL, producer, NULL);
    if (rc != 0)
        perror("pthread_create fail");

    // join all
    pthread_join(producer_tid, NULL);

    pthread_mutex_lock(&m);
    while( queue_size > 0 )
        pthread_cond_wait(&cv_notfull, &m);
    is_cpu_running = 0;
    pthread_cond_broadcast(&cv_notempty);
    pthread_mutex_unlock(&m);

    for(int64_t i=0; i<num_cpus; i++) {
        pthread_join(tids[i], NULL);
    }
    pthread_join(tracker_tid, NULL);

    pthread_mutex_destroy(&m);
    pthread_cond_destroy(&cv_notfull);
    pthread_cond_destroy(&cv_notempty);


    clock_gettime(CLOCK_MONOTONIC, &end);
    int64_t total_execution_time = (end.tv_sec - start.tv_sec) * 1000000000 + (end.tv_nsec - start.tv_nsec)/1000;

    double average_waiting_time_of_all_threads=0;
    for(int64_t i=0; i<num_cpus; i++) {
        average_waiting_time_of_all_threads+=avg_lock_wait_time[i];
        printf("CPU ID : %ld\n", i);
        printf("Number of lock requests : %ld \n", num_lock_reqs[i]);
        printf("Number of Tasks done: %ld \n", total_tasks[i]);
        printf("Average waiting time for lock : %ld us\n", avg_lock_wait_time[i]);
        printf("Max waiting time of a task : %ld us\n", max_task_wait_time[i]);
        printf("Min waiting time of a task : %ld us\n", min_task_wait_time[i]);
        printf("Average waiting time of a task : %ld us\n", avg_task_wait_time[i]);
        printf("\n");
    }
    average_waiting_time_of_all_threads/=num_cpus;
    printf("Number of drops done: %ld\n", reqs_dropped);
    printf("Average size of ready queue : %ld\n", avg_ready_queue_size);
    printf("Total execution time for all the requests : %ld us\n", total_execution_time);
    printf("Average waiting time for all threads %f\n",average_waiting_time_of_all_threads);

    free(num_lock_reqs);
    free(total_tasks);
    free(avg_lock_wait_time);
    free(max_task_wait_time);
    free(min_task_wait_time);
    free(avg_task_wait_time);
    free(ready_queue);

    return 0;
}
