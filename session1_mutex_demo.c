/*
 * Practical Session 1: Mutex Lock Demonstration
 * Objective: Demonstrate mutual exclusion using pthread mutex locks
 * Compile: gcc session1_mutex_demo.c -o session1 -lpthread
 * Run:     ./session1
 */

#include <stdio.h>
#include <pthread.h>

#define NUM_THREADS     5
#define INCREMENT_COUNT 100000

long counter = 0;
pthread_mutex_t mutex;

/* ── Thread function WITH mutex ── */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex);   // lock
        counter++;
        pthread_mutex_unlock(&mutex); // unlock
    }
    return NULL;
}

/* ── Thread function WITHOUT mutex ── */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        counter++;   // race condition here!
    }
    return NULL;
}

/* ── Run WITH mutex ── */
void run_with_mutex() {
    pthread_t threads[NUM_THREADS];
    counter = 0;

    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_mutex, NULL);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    pthread_mutex_destroy(&mutex);

    printf("[WITH MUTEX]    Expected: %d  |  Got: %ld  |  %s\n",
           NUM_THREADS * INCREMENT_COUNT,
           counter,
           (counter == NUM_THREADS * INCREMENT_COUNT) ? "CORRECT" : "WRONG");
}

/* ── Run WITHOUT mutex ── */
void run_without_mutex() {
    pthread_t threads[NUM_THREADS];
    counter = 0;

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_without_mutex, NULL);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("[WITHOUT MUTEX] Expected: %d  |  Got: %ld  |  %s\n",
           NUM_THREADS * INCREMENT_COUNT,
           counter,
           (counter == NUM_THREADS * INCREMENT_COUNT) ? "CORRECT (lucky)" : "WRONG (race condition)");
}

int main() {
    printf("=========================================\n");
    printf("  Practical Session 1: Mutex Lock Demo  \n");
    printf("=========================================\n\n");
    printf("Threads: %d  |  Increments each: %d\n\n", NUM_THREADS, INCREMENT_COUNT);

    run_with_mutex();
    run_without_mutex();

    printf("\nNote: Run WITHOUT mutex multiple times to see");
    printf(" non-deterministic (different) results each time!\n");
    return 0;
}
