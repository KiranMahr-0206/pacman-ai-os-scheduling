#ifndef GHOST_WORKER_H
#define GHOST_WORKER_H

#include "../game_state.h"

// executing a single ghost worker pathfinding and movement step
void ghost_worker_execute_job(GameState *state, int ghost_id, bool can_move);

#endif
