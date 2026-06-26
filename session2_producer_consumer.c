/*
 * Practical Session 2: Producer-Consumer Simulation
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores
 * Compile: gcc session2_producer_consumer.c -o session2 -lpthread
 * Run:     ./session2
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE    5
#define PRODUCER_ITEMS 10

/* ── Circular buffer ── */
int buffer[BUFFER_SIZE];
int in  = 0;   // next write slot
int out = 0;   // next read slot

/* ── Three semaphores ── */
sem_t mutex_sem;   // mutual exclusion (init = 1)
sem_t empty_sem;   // number of empty slots (init = BUFFER_SIZE)
sem_t full_sem;    // number of filled slots (init = 0)

/* ── Helper: print current buffer state ── */
void print_buffer(const char *label) {
    printf("  %-10s Buffer: [", label);
    for (int i = 0; i < BUFFER_SIZE; i++) {
        if (buffer[i] >= 0)
            printf("%2d", buffer[i]);
        else
            printf(" _");
        if (i < BUFFER_SIZE - 1) printf("|");
    }
    printf("]\n");
}

/* ── Producer thread ── */
void *producer(void *arg) {
    for (int item = 1; item <= PRODUCER_ITEMS; item++) {
        sleep(rand() % 2);          // simulate variable production time

        sem_wait(&empty_sem);       // wait for an empty slot
        sem_wait(&mutex_sem);       // enter critical section

        buffer[in] = item;
        printf("[PRODUCER] Produced item %2d → slot %d\n", item, in);
        in = (in + 1) % BUFFER_SIZE;
        print_buffer("After");

        sem_post(&mutex_sem);       // leave critical section
        sem_post(&full_sem);        // signal one more filled slot
    }
    return NULL;
}

/* ── Consumer thread ── */
void *consumer(void *arg) {
    for (int i = 0; i < PRODUCER_ITEMS; i++) {
        sleep(rand() % 3);          // simulate variable consumption time

        sem_wait(&full_sem);        // wait for a filled slot
        sem_wait(&mutex_sem);       // enter critical section

        int item = buffer[out];
        buffer[out] = -1;           // mark slot empty
        printf("[CONSUMER] Consumed item %2d ← slot %d\n", item, out);
        out = (out + 1) % BUFFER_SIZE;
        print_buffer("After");

        sem_post(&mutex_sem);       // leave critical section
        sem_post(&empty_sem);       // signal one more empty slot
    }
    return NULL;
}

int main() {
    printf("=======================================================\n");
    printf("  Practical Session 2: Producer-Consumer Simulation   \n");
    printf("=======================================================\n\n");
    printf("Buffer size: %d  |  Items to produce: %d\n\n", BUFFER_SIZE, PRODUCER_ITEMS);

    /* Initialize buffer with -1 (empty marker) */
    for (int i = 0; i < BUFFER_SIZE; i++) buffer[i] = -1;

    /* Initialize semaphores */
    sem_init(&mutex_sem, 0, 1);           // binary mutex
    sem_init(&empty_sem, 0, BUFFER_SIZE); // all slots empty
    sem_init(&full_sem,  0, 0);           // no filled slots yet

    pthread_t prod_thread, cons_thread;
    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    /* Cleanup */
    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nAll %d items produced and consumed successfully.\n", PRODUCER_ITEMS);
    printf("Tip: Adjust sleep() values to simulate speed differences.\n");
    return 0;
}
