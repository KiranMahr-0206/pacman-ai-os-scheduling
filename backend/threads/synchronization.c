#include "synchronization.h"

bool sync_init(SyncContext *ctx) {
    if (!ctx) {
        return false;
    }
    if (pthread_mutex_init(&ctx->state_mutex, NULL) != 0) {
        return false;
    }
    if (pthread_mutex_init(&ctx->queue_mutex, NULL) != 0) {
        pthread_mutex_destroy(&ctx->state_mutex);
        return false;
    }

    // initializing start and completion semaphores for every ghost worker slot
    for (int i = 0; i < 8; ++i) {
        if (sem_init(&ctx->worker_start_sem[i], 0, 0) != 0) {
            for (int j = 0; j < i; ++j) {
                sem_destroy(&ctx->worker_start_sem[j]);
                sem_destroy(&ctx->worker_done_sem[j]);
            }
            pthread_mutex_destroy(&ctx->queue_mutex);
            pthread_mutex_destroy(&ctx->state_mutex);
            return false;
        }
        if (sem_init(&ctx->worker_done_sem[i], 0, 0) != 0) {
            sem_destroy(&ctx->worker_start_sem[i]);
            for (int j = 0; j < i; ++j) {
                sem_destroy(&ctx->worker_start_sem[j]);
                sem_destroy(&ctx->worker_done_sem[j]);
            }
            pthread_mutex_destroy(&ctx->queue_mutex);
            pthread_mutex_destroy(&ctx->state_mutex);
            return false;
        }
    }

    ctx->initialized = true;
    return true;
}

void sync_destroy(SyncContext *ctx) {
    if (!ctx || !ctx->initialized) {
        return;
    }
    for (int i = 0; i < 8; ++i) {
        sem_destroy(&ctx->worker_start_sem[i]);
        sem_destroy(&ctx->worker_done_sem[i]);
    }
    pthread_mutex_destroy(&ctx->queue_mutex);
    pthread_mutex_destroy(&ctx->state_mutex);
    ctx->initialized = false;
}

void sync_lock_state(SyncContext *ctx) {
    if (ctx && ctx->initialized) {
        pthread_mutex_lock(&ctx->state_mutex);
    }
}

void sync_unlock_state(SyncContext *ctx) {
    if (ctx && ctx->initialized) {
        pthread_mutex_unlock(&ctx->state_mutex);
    }
}
