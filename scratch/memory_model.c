/*
 * CONCURRENCY AND MEMORY MODEL LAB
 * * OBJECTIVE: Observe compiler instruction reordering, data races, hardware 
 * architecture memory models, and atomic synchronization primitives.
 *
 * METHODOLOGY: Sequential execution of defined analytical tasks.
 */

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <stdint.h>

/*
 * TASK 1: COMPILER OPTIMIZATION ANALYSIS
 * 1. Compile baseline: gcc -O0 lab.c -pthread -o lab_unopt
 * 2. Generate assembly: gcc -O0 -S lab.c -o lab_unopt.s
 * 3. Compile optimized: gcc -O3 lab.c -pthread -o lab_opt
 * 4. Generate assembly: gcc -O3 -S lab.c -o lab_opt.s
 * 5. Inspect both assembly files. Locate the `thread` function.
 * Observe how -O3 statically resolves `int a = *y;` to `a = 2;` 
 * eliminating the memory load due to the preceding `*y = 2;`.
 * The compiler assumes single-threaded data flow.
 *
 * TASK 2: DATA RACE DETECTION
 * 1. Compile with ThreadSanitizer: gcc -O3 -fsanitize=thread -g lab.c -pthread -o lab_tsan
 * 2. Execute ./lab_tsan. Observe the output.
 * TSAN will identify concurrent unsynchronized reads and writes to x, y, and notphi.
 * Undefined behavior is present.
 */

/*
 * TASK 3: ATOMIC REFRACTORING (DATA ABSTRACTION)
 * Modify the struct to eliminate Undefined Behavior.
 * Disable the current raw pointers. Enable the C11 atomic types.
 */
typedef struct {
    // int* x;             // DISABLE this line
    // int* y;             // DISABLE this line
    // bool* notphi;       // DISABLE this line
    
    atomic_int* x;   // ENABLE this line
    atomic_int* y;   // ENABLE this line
    atomic_bool* notphi; // ENABLE this line
    int which;
} payload_t;

void* thread(void * payload) {
    /*
     * TASK 4: ATOMIC MEMORY ACCESS
     * Convert raw pointer dereferences to atomic operations.
     * Use memory_order_relaxed initially to prevent compiler optimizations 
     * while allowing hardware-level instruction reordering.
     */
    
    payload_t* p = (payload_t*)payload;
    
    // int* x = p->x;                 // DISABLE
    // int* y = p->y;                 // DISABLE
    // bool* notphi = p->notphi;      // DISABLE
    int which = p->which;

    if (which == 1) {
        /*
         * DISABLE the next 5 lines.
         */
        // *p->x = 1;
        // *p->y = 2;
        // int a = *p->y;
        // // printf("T1: read a = %d\n", a); // I/O operations act as implicit memory barriers. Remove.
        // if (a != 1) *p->notphi = true;

        /*
         * ENABLE the following block.
         */
        atomic_store_explicit(p->x, 1, memory_order_release);
        atomic_store_explicit(p->y, 2, memory_order_release);
        int a = atomic_load_explicit(p->y, memory_order_acquire);
        if (a != 1) atomic_store_explicit(p->notphi, true, memory_order_release);
    }
    else {
        /*
         * DISABLE the next 5 lines.
         */
        // *p->y = 1;
        // *p->x = 2;
        // int b = *p->x;
        // // printf("T2: read b = %d\n", b); // Remove I/O.
        // if (b != 1) *p->notphi = true;

        /*
         * ENABLE the following block.
         */
        atomic_store_explicit(p->y, 1, memory_order_release);
        atomic_store_explicit(p->x, 2, memory_order_release);
        int b = atomic_load_explicit(p->x, memory_order_acquire);
        if (b != 1) atomic_store_explicit(p->notphi, true, memory_order_release);
    }
    return NULL;
}

int main() {
    /*
     * TASK 5: EXECUTION ITERATION
     * The target anomaly requires specific hardware instruction interleaving.
     * Wrap the thread execution in an infinite while(true) loop.
     * Increment an 'attempts' counter. Break and print when (!atomic_load(&notphi)) is true.
     */

    uint64_t attempts = 0;

    atomic_int x; atomic_init(&x, 0);
    atomic_int y; atomic_init(&y, 0);
    atomic_bool notphi; atomic_init(&notphi, false);
    
    payload_t* payloads = (payload_t*)( malloc(sizeof(payload_t)*2) );

    payloads[0].x = &x; payloads[1].x = &x;
    payloads[0].y = &y; payloads[1].y = &y;
    payloads[0].notphi = &notphi; payloads[1].notphi = &notphi;
     
    payloads[0].which = 1;
    payloads[1].which = 2;

    pthread_t tid1, tid2;
    while (true) {  // ENABLE looping structure for testing memory models
        
        // int x = 0; // DISABLE
        // int y = 0; // DISABLE
        // bool notphi = false; // DISABLE
        
        // DISABLE raw assignment
        // payloads[0].x      = payloads[1].x      = &x;
        // payloads[0].y      = payloads[1].y      = &y;
        // payloads[0].notphi = payloads[1].notphi = &notphi;

        // add full fence
        atomic_store_explicit(&x, 0, memory_order_release);
        atomic_store_explicit(&y, 0, memory_order_release);
        atomic_thread_fence(memory_order_seq_cst);
    
        // Casts omitted. Compile with appropriate warnings (-Wall).
        pthread_create(&tid1, NULL, thread, payloads+0);
        pthread_create(&tid2, NULL, thread, payloads+1);
        pthread_join(tid1, NULL);
        pthread_join(tid2, NULL);
        
        // printf("[MAIN] Reached state? = %d\n", (!notphi));
        if (!atomic_load_explicit(&notphi, memory_order_acquire)) {
            printf("[MAIN] Reached state PHI=%d @ attempt %lu\n", (!notphi), attempts);
            break;
        }
        
        attempts++;
    } // END loop
    
    free(payloads);

    /*
     * TASK 6: ARCHITECTURE OBSERVATION
     * Execute the fully atomic, loop-wrapped code on an x86/x64 machine.
     * It will execute infinitely. x86 utilizes Total Store Order (TSO) which 
     * prevents Store-Store hardware reordering.
     * Execute the exact same binary on an ARM machine (e.g., Apple Silicon, Raspberry Pi).
     * The loop will break. ARM's weak memory model allows the hardware to commit 
     * instructions out-of-order, triggering the anomaly despite the C compiler's constraints.
     *
     * TASK 7: STRICT SYNCHRONIZATION
     * Change all `memory_order_relaxed` flags to `memory_order_seq_cst`.
     * Execute on the ARM machine again.
     * The loop will now execute infinitely. `seq_cst` emits hardware-level 
     * memory fence instructions (e.g., DMB on ARM) to enforce strict 
     * sequential consistency across all threads, overriding the weak architecture.
     */

    return 0;
}