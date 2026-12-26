#ifndef PATHFINDING_H
#define PATHFINDING_H

#include "../game_state.h"

// computing shortest next step direction from (sx, sy) to (tx, ty) using bfs
Direction pathfinding_next_step(const GameState *state, int sx, int sy, int tx, int ty, int *out_distance);

#endif
