#include "powerups.h"
#include "extra_ghost.h"

void powerups_collect_bonus(GameState *state) {
    if (!state) {
        return;
    }
    state->score += BONUS_BALL_POINTS;
    state->powerups.bonus_active = false;
    state->powerups.bonus_ttl_sec = 0.0;
}

bool powerups_collect_red(GameState *state, ThreadManager *tm) {
    if (!state) {
        return false;
    }
    state->powerups.red_active = false;
    state->powerups.red_ttl_sec = 0.0;
    return extra_ghost_spawn(state, tm, EXTRA_GHOST_DURATION_SEC);
}

void powerups_update(GameState *state, ThreadManager *tm, double dt_sec) {
    if (!state || dt_sec <= 0.0) {
        return;
    }
    if (state->powerups.bonus_active) {
        state->powerups.bonus_ttl_sec -= dt_sec;
        if (state->powerups.bonus_ttl_sec <= 0.0) {
            state->powerups.bonus_active = false;
            state->powerups.bonus_ttl_sec = 0.0;
        }
    }
    if (state->powerups.red_active) {
        state->powerups.red_ttl_sec -= dt_sec;
        if (state->powerups.red_ttl_sec <= 0.0) {
            state->powerups.red_active = false;
            state->powerups.red_ttl_sec = 0.0;
        }
    }
    extra_ghost_tick(state, tm, dt_sec);
}
