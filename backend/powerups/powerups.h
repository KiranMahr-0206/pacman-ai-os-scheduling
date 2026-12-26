#ifndef POWERUPS_H
#define POWERUPS_H

#include "../game_state.h"
#include "../threads/thread_manager.h"

#define BONUS_BALL_POINTS 20
#define BONUS_BALL_DURATION_SEC 5.0
#define RED_BALL_DURATION_SEC 8.0
#define EXTRA_GHOST_DURATION_SEC 10.0

// handling golden bonus ball collection and score increment
void powerups_collect_bonus(GameState *state);

// handling red summoning ball collection and temporary ghost creation
bool powerups_collect_red(GameState *state, ThreadManager *tm);

// advancing powerup and temporary ghost countdown timers
void powerups_update(GameState *state, ThreadManager *tm, double dt_sec);

#endif
