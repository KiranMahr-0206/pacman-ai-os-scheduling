#include "scheduler.h"

#include <stdlib.h>

void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices);

// calculating future step target from pacman's current trajectory when no replay future is loaded
static void estimate_default_future(const GameState *state, int *out_x, int *out_y) {
    int dx = 0;
    int dy = 0;
    if (state->pac_dir == DIR_UP) dy = -1;
    else if (state->pac_dir == DIR_RIGHT) dx = 1;
    else if (state->pac_dir == DIR_DOWN) dy = 1;
    else if (state->pac_dir == DIR_LEFT) dx = -1;

    int nx = state->pac_x + dx;
    int ny = state->pac_y + dy;
    if (game_state_is_walkable(state, nx, ny)) {
        *out_x = nx;
        *out_y = ny;
    } else {
        *out_x = state->pac_x;
        *out_y = state->pac_y;
    }
}

void schedule_oracle(const GameState *state, ScheduleFrameResult *result) {
    if (!state || !result || result->num_jobs <= 0) {
        return;
    }
    int n = result->num_jobs;
    int order[MAX_GHOSTS];

    int future_x = state->oracle_next_x;
    int future_y = state->oracle_next_y;
    if (!state->has_oracle_next) {
        estimate_default_future(state, &future_x, &future_y);
    }

    // computing each ghost's distance to pacman's recorded future position
    for (int i = 0; i < n; ++i) {
        int gid = result->jobs[i].ghost_id;
        int gx = state->ghosts[gid].x;
        int gy = state->ghosts[gid].y;
        result->jobs[i].oracle_distance = abs(gx - future_x) + abs(gy - future_y);
        order[i] = i;
    }

    // sorting ghost jobs by shortest distance to pacman's true future position
    for (int i = 0; i < n - 1; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int da = result->jobs[order[i]].oracle_distance;
            int db = result->jobs[order[j]].oracle_distance;
            if (db < da) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    scheduler_finalize_order(result, order);
}
