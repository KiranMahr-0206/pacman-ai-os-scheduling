#include "ghost_worker.h"
#include "ghost.h"
#include "pathfinding.h"

#include <unistd.h>

void ghost_worker_execute_job(GameState *state, int ghost_id, bool can_move) {
    if (!state || ghost_id < 0 || ghost_id >= MAX_GHOSTS) {
        return;
    }
    GhostState *ghost = &state->ghosts[ghost_id];
    if (!ghost->active) {
        return;
    }

    // calculating target and shortest path direction for this ghost
    ghost_select_target(state, ghost);
    int dist = 0;
    Direction next_dir = pathfinding_next_step(state, ghost->x, ghost->y, ghost->target_x, ghost->target_y, &dist);

    // simulating optional delayed worker fault condition when configured
    if (ghost->delayed_worker_us > 0) {
        int delay = ghost->delayed_worker_us > 5000 ? 5000 : ghost->delayed_worker_us;
        usleep((useconds_t)delay);
    }

    if (can_move) {
        ghost_apply_step(state, ghost, next_dir);
    }
}
