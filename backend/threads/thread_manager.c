#include "thread_manager.h"
#include "../ghosts/ghost_worker.h"

#include <string.h>

// running per-ghost worker loop synchronized via posix semaphores and state mutex
static void *ghost_worker_thread_entry(void *arg) {
    GhostWorkerSlot *slot = (GhostWorkerSlot *)arg;
    ThreadManager *tm = slot->manager;
    int gid = slot->ghost_id;

    while (true) {
        sem_wait(&tm->sync.worker_start_sem[gid]);

        if (!slot->running) {
            sem_post(&tm->sync.worker_done_sem[gid]);
            break;
        }

        // locking shared game state while executing ghost pathfinding job
        sync_lock_state(&tm->sync);
        ghost_worker_execute_job(tm->state, gid, slot->pending_move);
        sync_unlock_state(&tm->sync);

        sem_post(&tm->sync.worker_done_sem[gid]);
    }
    return NULL;
}

bool thread_manager_init(ThreadManager *tm, GameState *state) {
    if (!tm || !state) {
        return false;
    }
    memset(tm, 0, sizeof(ThreadManager));
    tm->state = state;

    if (!sync_init(&tm->sync)) {
        return false;
    }

    for (int i = 0; i < MAX_GHOSTS; ++i) {
        tm->slots[i].ghost_id = i;
        tm->slots[i].manager = tm;
        tm->slots[i].running = false;
        tm->slots[i].thread_created = false;
        tm->slots[i].pending_move = false;
    }

    tm->initialized = true;

    // creating worker threads for initially active ghosts
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        if (state->ghosts[i].active) {
            if (!thread_manager_spawn_ghost(tm, i)) {
                thread_manager_shutdown(tm);
                return false;
            }
        }
    }
    return true;
}

bool thread_manager_spawn_ghost(ThreadManager *tm, int ghost_id) {
    if (!tm || !tm->initialized || ghost_id < 0 || ghost_id >= MAX_GHOSTS) {
        return false;
    }
    GhostWorkerSlot *slot = &tm->slots[ghost_id];
    if (slot->thread_created) {
        return true;
    }
    slot->running = true;
    slot->pending_move = false;

    // creating the ghost worker thread
    if (pthread_create(&slot->thread, NULL, ghost_worker_thread_entry, slot) != 0) {
        slot->running = false;
        return false;
    }
    slot->thread_created = true;
    return true;
}

void thread_manager_stop_ghost(ThreadManager *tm, int ghost_id) {
    if (!tm || !tm->initialized || ghost_id < 0 || ghost_id >= MAX_GHOSTS) {
        return;
    }
    GhostWorkerSlot *slot = &tm->slots[ghost_id];
    if (!slot->thread_created) {
        return;
    }

    slot->running = false;
    sem_post(&tm->sync.worker_start_sem[ghost_id]);
    sem_wait(&tm->sync.worker_done_sem[ghost_id]);
    pthread_join(slot->thread, NULL);
    slot->thread_created = false;
}

void thread_manager_dispatch_frame(ThreadManager *tm, const ScheduleFrameResult *sched_result) {
    if (!tm || !tm->initialized || !sched_result) {
        return;
    }

    // dispatching jobs in scheduled execution order
    for (int k = 0; k < sched_result->num_jobs; ++k) {
        int job_idx = sched_result->order[k];
        const GhostJob *job = &sched_result->jobs[job_idx];
        int gid = job->ghost_id;

        if (gid < 0 || gid >= MAX_GHOSTS || !tm->state->ghosts[gid].active) {
            continue;
        }
        if (!tm->slots[gid].thread_created) {
            if (!thread_manager_spawn_ghost(tm, gid)) {
                continue;
            }
        }

        // allowing ghosts to move only once every 3 game frames
        tm->slots[gid].pending_move = job->completed && (tm->state->frame % 3 == 0);
        sem_post(&tm->sync.worker_start_sem[gid]);
        sem_wait(&tm->sync.worker_done_sem[gid]);
    }
}

void thread_manager_shutdown(ThreadManager *tm) {
    if (!tm || !tm->initialized) {
        return;
    }
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        thread_manager_stop_ghost(tm, i);
    }
    sync_destroy(&tm->sync);
    tm->initialized = false;
}
