#ifndef GHOST_H
#define GHOST_H

#include "../game_state.h"

// initializing ghost target selection based on ghost personality and scheduler mode
void ghost_select_target(const GameState *state, GhostState *ghost);

// advancing ghost position by one or more steps according to speed multiplier
void ghost_apply_step(const GameState *state, GhostState *ghost, Direction dir);

#endif
