#include "ghost.h"

void ghost_select_target(const GameState *state, GhostState *ghost) {
    if (!state || !ghost) {
        return;
    }

    // assigning distinct pursuit offsets by ghost id while temporary ghost targets directly
    if (ghost->is_temporary) {
        ghost->target_x = state->pac_x;
        ghost->target_y = state->pac_y;
        return;
    }

    if (state->scheduler == SCHED_AI && state->ai_info.predicted_x > 0) {
        ghost->target_x = state->ai_info.predicted_x;
        ghost->target_y = state->ai_info.predicted_y;
        return;
    }

    if (state->scheduler == SCHED_ORACLE && state->has_oracle_next) {
        ghost->target_x = state->oracle_next_x;
        ghost->target_y = state->oracle_next_y;
        return;
    }

    int tx = state->pac_x;
    int ty = state->pac_y;

    // adding mild flanking offsets for secondary ghosts
    if (ghost->id == 1) {
        if (state->pac_dir == DIR_RIGHT) tx += 2;
        else if (state->pac_dir == DIR_LEFT) tx -= 2;
        else if (state->pac_dir == DIR_UP) ty -= 2;
        else if (state->pac_dir == DIR_DOWN) ty += 2;
    } else if (ghost->id == 2) {
        if (state->pac_dir == DIR_RIGHT) tx -= 1;
        else if (state->pac_dir == DIR_LEFT) tx += 1;
    }

    if (tx < 1) tx = 1;
    if (tx >= MAZE_COLS - 1) tx = MAZE_COLS - 2;
    if (ty < 1) ty = 1;
    if (ty >= MAZE_ROWS - 1) ty = MAZE_ROWS - 2;

    if (game_state_is_walkable(state, tx, ty)) {
        ghost->target_x = tx;
        ghost->target_y = ty;
    } else {
        ghost->target_x = state->pac_x;
        ghost->target_y = state->pac_y;
    }
}

void ghost_apply_step(const GameState *state, GhostState *ghost, Direction dir) {
    if (!state || !ghost || dir == DIR_NONE) {
        return;
    }

    static const int DX[4] = {0, 1, 0, -1};
    static const int DY[4] = {-1, 0, 1, 0};

    int steps = ghost->speed_multiplier > 0 ? ghost->speed_multiplier : 1;
    for (int s = 0; s < steps; ++s) {
        int nx = ghost->x + DX[dir];
        int ny = ghost->y + DY[dir];

        if (ny == 10 && nx < 0) nx = MAZE_COLS - 1;
        else if (ny == 10 && nx >= MAZE_COLS) nx = 0;

        if (game_state_is_walkable(state, nx, ny)) {
            ghost->x = nx;
            ghost->y = ny;
            ghost->dir = dir;
        } else {
            break;
        }
    }
}
