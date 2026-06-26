/*
 * Practical Session 4: Shared Memory Programming
 * Objective: Implement inter-process communication (IPC) using shared memory
 * Compile: gcc session4_shared_memory.c -o session4
 * Run:     ./session4
 *
 * Applications: Database servers, Web servers,
 *               Scientific computing, Real-time systems
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <unistd.h>

#define SHM_SIZE  1024
#define SHM_KEY   0x5678
#define SEM_KEY   0x1234

/* ── Semaphore union required by semctl ── */
union semun {
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};

/* ── P (wait): decrement semaphore ── */
void sem_wait_op(int semid) {
    struct sembuf sb = {0, -1, 0};
    semop(semid, &sb, 1);
}

/* ── V (signal): increment semaphore ── */
void sem_signal_op(int semid) {
    struct sembuf sb = {0, 1, 0};
    semop(semid, &sb, 1);
}

/* ── Shared memory structure ── */
typedef struct {
    int  message_ready;        // flag: 1 = data written, 0 = empty
    char message[SHM_SIZE];   // data payload
    int  value;               // example integer field
} SharedData;

int main() {
    printf("=====================================================\n");
    printf("  Practical Session 4: Shared Memory Programming   \n");
    printf("=====================================================\n\n");

    /* ── Step 1: Create semaphore ── */
    int semid = semget(SEM_KEY, 1, IPC_CREAT | 0666);
    if (semid < 0) { perror("semget"); exit(1); }

    union semun su;
    su.val = 1;   // init to 1 (unlocked)
    semctl(semid, 0, SETVAL, su);
    printf("[MAIN]   Semaphore created (key=0x%X)\n", SEM_KEY);

    /* ── Step 2: Create shared memory segment ── */
    int shmid = shmget(SHM_KEY, sizeof(SharedData), IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); exit(1); }
    printf("[MAIN]   Shared memory created (key=0x%X, size=%zu bytes)\n\n",
           SHM_KEY, sizeof(SharedData));

    /* ── Step 3: Fork into parent (reader) and child (writer) ── */
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        exit(1);

    } else if (pid == 0) {
        /* ════════════════════════════
           CHILD PROCESS — Writer
           ════════════════════════════ */
        SharedData *shm = (SharedData *)shmat(shmid, NULL, 0);
        if (shm == (void *)-1) { perror("shmat [child]"); exit(1); }

        sem_wait_op(semid);   /* lock */

        printf("[CHILD]  Attaching to shared memory (PID=%d)\n", getpid());
        shm->message_ready = 0;
        snprintf(shm->message, SHM_SIZE,
                 "Hello from Child! PID=%d", getpid());
        shm->value = 42;
        shm->message_ready = 1;

        printf("[CHILD]  Wrote message : \"%s\"\n", shm->message);
        printf("[CHILD]  Wrote value   : %d\n", shm->value);

        sem_signal_op(semid); /* unlock */

        shmdt(shm);   /* detach */
        exit(0);

    } else {
        /* ════════════════════════════
           PARENT PROCESS — Reader
           ════════════════════════════ */
        wait(NULL);   /* wait for child to finish writing */

        SharedData *shm = (SharedData *)shmat(shmid, NULL, 0);
        if (shm == (void *)-1) { perror("shmat [parent]"); exit(1); }

        sem_wait_op(semid);   /* lock */

        printf("\n[PARENT] Attaching to shared memory (PID=%d)\n", getpid());
        if (shm->message_ready) {
            printf("[PARENT] Read message : \"%s\"\n", shm->message);
            printf("[PARENT] Read value   : %d\n", shm->value);
        } else {
            printf("[PARENT] No data available in shared memory.\n");
        }

        sem_signal_op(semid); /* unlock */

        shmdt(shm);   /* detach */

        /* ── Step 4: Cleanup ── */
        shmctl(shmid, IPC_RMID, NULL);   /* remove shared memory */
        semctl(semid, 0, IPC_RMID);      /* remove semaphore */

        printf("\n[MAIN]   Shared memory and semaphore cleaned up (IPC_RMID).\n");
        printf("\nApplications of Shared Memory IPC:\n");
        printf("  ✓ Database servers  (e.g., PostgreSQL shared buffer pool)\n");
        printf("  ✓ Web servers       (e.g., Nginx worker processes)\n");
        printf("  ✓ Scientific computing (parallel simulations)\n");
        printf("  ✓ Real-time systems (sensor data pipelines)\n");
        printf("\nNote: Shared memory + semaphores = foundation of high-performance IPC in Linux.\n");
    }

    return 0;
}
