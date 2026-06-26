/*
 * Practical Session 3: Semaphore Implementation in C
 * Objective: Compare mutex locks and semaphores for protecting shared resources
 * Compile: gcc session3_semaphore_demo.c -o session3 -lpthread
 * Run:     ./session3
 */

#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#define NUM_THREADS     6
#define INCREMENT_COUNT 100000
#define MAX_CONCURRENT  3    /* counting semaphore: allow 3 threads at once */

/* ── Shared counters ── */
long counter_mutex = 0;
long counter_sem   = 0;

/* ── Synchronization primitives ── */
pthread_mutex_t mutex;
sem_t binary_sem;
sem_t counting_sem;

/* ─────────────────────────────────────────────
   PART 1: Mutex-protected increment
───────────────────────────────────────────── */
void *mutex_increment(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex);
        counter_mutex++;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

/* ─────────────────────────────────────────────
   PART 2: Binary semaphore-protected increment
───────────────────────────────────────────── */
void *sem_increment(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        sem_wait(&binary_sem);   // P (wait/decrement)
        counter_sem++;
        sem_post(&binary_sem);   // V (signal/increment)
    }
    return NULL;
}

/* ─────────────────────────────────────────────
   PART 3: Counting semaphore (resource pool)
   Allows MAX_CONCURRENT threads simultaneously
───────────────────────────────────────────── */
void *counting_sem_task(void *arg) {
    int id = *(int *)arg;

    sem_wait(&counting_sem);     // acquire resource slot
    printf("  Thread %d ENTERED  (max concurrent = %d)\n", id, MAX_CONCURRENT);

    /* Simulate work */
    struct timespec ts = {0, 150000000}; // 150 ms
    nanosleep(&ts, NULL);

    printf("  Thread %d EXITING\n", id);
    sem_post(&counting_sem);     // release resource slot

    return NULL;
}

/* ── Utility: elapsed time in ms ── */
long elapsed_ms(struct timespec s, struct timespec e) {
    return (e.tv_sec - s.tv_sec) * 1000L +
           (e.tv_nsec - s.tv_nsec) / 1000000L;
}

int main() {
    printf("====================================================\n");
    printf("  Practical Session 3: Semaphore Implementation    \n");
    printf("====================================================\n\n");

    pthread_t threads[NUM_THREADS];
    struct timespec start, end;

    /* ── PART 1: Mutex ── */
    printf("--- Part 1: Mutex Lock ---\n");
    pthread_mutex_init(&mutex, NULL);
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, mutex_increment, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &end);
    pthread_mutex_destroy(&mutex);
    printf("Counter = %ld | Expected = %d | Time = %ld ms\n\n",
           counter_mutex, NUM_THREADS * INCREMENT_COUNT, elapsed_ms(start, end));

    /* ── PART 2: Binary Semaphore ── */
    printf("--- Part 2: Binary Semaphore ---\n");
    sem_init(&binary_sem, 0, 1);
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, sem_increment, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &end);
    sem_destroy(&binary_sem);
    printf("Counter = %ld | Expected = %d | Time = %ld ms\n\n",
           counter_sem, NUM_THREADS * INCREMENT_COUNT, elapsed_ms(start, end));

    /* ── PART 3: Counting Semaphore ── */
    printf("--- Part 3: Counting Semaphore (Resource Pool) ---\n");
    printf("%d threads competing for %d resource slots:\n\n", NUM_THREADS, MAX_CONCURRENT);
    sem_init(&counting_sem, 0, MAX_CONCURRENT);

    int ids[NUM_THREADS];
    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, counting_sem_task, &ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    sem_destroy(&counting_sem);

    printf("\n====================================================\n");
    printf("Key Takeaway:\n");
    printf("  Semaphores  → flexible (counting), use for resource pools\n");
    printf("  Mutex locks → simpler, best for binary (1 thread at a time) exclusion\n");
    printf("Discussion:  When would you use a counting semaphore over a mutex?\n");
    printf("  Answer: When you allow N threads (not just 1) to access a shared resource.\n");
    return 0;
}
