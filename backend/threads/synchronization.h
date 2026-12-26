#ifndef SYNCHRONIZATION_H
#define SYNCHRONIZATION_H

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

// grouping synchronization primitives for shared game state and worker barriers
typedef struct {
    pthread_mutex_t state_mutex;
    pthread_mutex_t queue_mutex;
    sem_t worker_start_sem[8];
    sem_t worker_done_sem[8];
    bool initialized;
} SyncContext;

// initializing mutexes and per-ghost posix semaphores
bool sync_init(SyncContext *ctx);

// destroying mutexes and semaphores cleanly
void sync_destroy(SyncContext *ctx);

// acquiring and releasing shared game state mutex
void sync_lock_state(SyncContext *ctx);
void sync_unlock_state(SyncContext *ctx);

#endif
