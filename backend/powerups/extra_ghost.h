#ifndef EXTRA_GHOST_H
#define EXTRA_GHOST_H

#include "../game_state.h"
#include "../threads/thread_manager.h"

// spawning one temporary fast ghost and its worker thread with concurrency limits
bool extra_ghost_spawn(GameState *state, ThreadManager *tm, double duration_sec);

// updating temporary ghost timers and stopping expired worker threads cleanly
void extra_ghost_tick(GameState *state, ThreadManager *tm, double dt_sec);

#endif
