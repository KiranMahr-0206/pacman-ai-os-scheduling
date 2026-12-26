#include "extra_ghost.h"

bool extra_ghost_spawn(GameState *state, ThreadManager *tm, double duration_sec) {
    if (!state) {
        return false;
    }

    // limiting concurrent ghosts to MAX_GHOSTS to prevent unbounded resource creation
    int active_count = 0;
    int free_slot = -1;
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        if (state->ghosts[i].active) {
            active_count++;
        } else if (free_slot == -1) {
            free_slot = i;
        }
    }

    if (active_count >= MAX_GHOSTS || free_slot == -1) {
        return false;
    }

    GhostState *g = &state->ghosts[free_slot];
    g->id = free_slot;
    g->x = 12;
    g->y = 10;
    g->target_x = state->pac_x;
    g->target_y = state->pac_y;
    g->dir = DIR_UP;
    g->base_priority = MAX_GHOSTS + 2;
    g->speed_multiplier = 2;
    g->active = true;
    g->is_temporary = true;
    g->remaining_duration_sec = (duration_sec > 0.0) ? duration_sec : 10.0;
    g->work_units = 140;
    g->delayed_worker_us = 0;

    state->num_ghosts = active_count + 1;
    state->powerups.extra_ghost_count++;

    if (tm && tm->initialized) {
        if (!thread_manager_spawn_ghost(tm, free_slot)) {
            g->active = false;
            g->is_temporary = false;
            state->num_ghosts = active_count;
            return false;
        }
    }
    return true;
}

void extra_ghost_tick(GameState *state, ThreadManager *tm, double dt_sec) {
    if (!state || dt_sec <= 0.0) {
        return;
    }

    int active_count = 0;
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        GhostState *g = &state->ghosts[i];
        if (!g->active) {
            continue;
        }
        if (g->is_temporary) {
            g->remaining_duration_sec -= dt_sec;
            if (g->remaining_duration_sec <= 0.0) {
                // stopping expired temporary ghost worker thread safely
                if (tm && tm->initialized) {
                    thread_manager_stop_ghost(tm, i);
                }
                g->active = false;
                g->is_temporary = false;
                g->remaining_duration_sec = 0.0;
                g->speed_multiplier = 1;
                continue;
            }
        }
        active_count++;
    }
    state->num_ghosts = active_count;
}
