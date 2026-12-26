#include "pathfinding.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    int x;
    int y;
} GridNode;

Direction pathfinding_next_step(const GameState *state, int sx, int sy, int tx, int ty, int *out_distance) {
    if (!state) {
        if (out_distance) *out_distance = 0;
        return DIR_NONE;
    }
    if (sx == tx && sy == ty) {
        if (out_distance) *out_distance = 0;
        return DIR_NONE;
    }

    bool visited[MAZE_ROWS][MAZE_COLS];
    int parent_dir[MAZE_ROWS][MAZE_COLS];
    int dist[MAZE_ROWS][MAZE_COLS];
    GridNode queue[MAZE_ROWS * MAZE_COLS];

    memset(visited, 0, sizeof(visited));
    for (int r = 0; r < MAZE_ROWS; ++r) {
        for (int c = 0; c < MAZE_COLS; ++c) {
            parent_dir[r][c] = DIR_NONE;
            dist[r][c] = -1;
        }
    }

    int head = 0;
    int tail = 0;
    queue[tail++] = (GridNode){sx, sy};
    visited[sy][sx] = true;
    dist[sy][sx] = 0;

    static const int DX[4] = {0, 1, 0, -1};
    static const int DY[4] = {-1, 0, 1, 0};

    bool found = false;

    // running breadth-first search across walkable 25x25 maze tiles
    while (head < tail) {
        GridNode cur = queue[head++];
        if (cur.x == tx && cur.y == ty) {
            found = true;
            break;
        }

        for (int d = 0; d < 4; ++d) {
            int nx = cur.x + DX[d];
            int ny = cur.y + DY[d];

            // supporting horizontal tunnel wrap on row 10
            if (ny == 10 && nx < 0) nx = MAZE_COLS - 1;
            else if (ny == 10 && nx >= MAZE_COLS) nx = 0;

            if (nx < 0 || nx >= MAZE_COLS || ny < 0 || ny >= MAZE_ROWS) {
                continue;
            }
            if (visited[ny][nx] || !game_state_is_walkable(state, nx, ny)) {
                continue;
            }

            visited[ny][nx] = true;
            dist[ny][nx] = dist[cur.y][cur.x] + 1;
            parent_dir[ny][nx] = (cur.x == sx && cur.y == sy) ? d : parent_dir[cur.y][cur.x];
            queue[tail++] = (GridNode){nx, ny};
        }
    }

    if (found) {
        if (out_distance) {
            *out_distance = dist[ty][tx];
        }
        return (Direction)parent_dir[ty][tx];
    }

    // falling back to greedy neighbor choice if target is unreachable
    int best_dir = DIR_NONE;
    int best_dist = 1000000;
    for (int d = 0; d < 4; ++d) {
        int nx = sx + DX[d];
        int ny = sy + DY[d];
        if (game_state_is_walkable(state, nx, ny)) {
            int md = abs(nx - tx) + abs(ny - ty);
            if (md < best_dist) {
                best_dist = md;
                best_dir = d;
            }
        }
    }
    if (out_distance) {
        *out_distance = best_dist;
    }
    return (Direction)best_dir;
}
