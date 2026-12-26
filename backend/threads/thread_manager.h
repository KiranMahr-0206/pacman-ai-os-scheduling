#ifndef THREAD_MANAGER_H
#define THREAD_MANAGER_H

#include "../game_state.h"
#include "../scheduler/scheduler.h"
#include "synchronization.h"

typedef struct ThreadManager ThreadManager;

typedef struct {
    int ghost_id;
    ThreadManager *manager;
    bool running;
    bool thread_created;
    bool pending_move;
    pthread_t thread;
} GhostWorkerSlot;

struct ThreadManager {
    GameState *state;
    SyncContext sync;
    GhostWorkerSlot slots[MAX_GHOSTS];
    bool initialized;
};

// initializing thread pool and synchronization context for active ghosts
bool thread_manager_init(ThreadManager *tm, GameState *state);

// creating a worker thread for a specific ghost slot
bool thread_manager_spawn_ghost(ThreadManager *tm, int ghost_id);

// stopping and joining a specific ghost worker thread safely
void thread_manager_stop_ghost(ThreadManager *tm, int ghost_id);

// dispatching scheduled jobs across ghost worker threads and waiting for completion
void thread_manager_dispatch_frame(ThreadManager *tm, const ScheduleFrameResult *sched_result);

// stopping and joining all worker threads and cleaning up synchronization resources
void thread_manager_shutdown(ThreadManager *tm);

#endif
