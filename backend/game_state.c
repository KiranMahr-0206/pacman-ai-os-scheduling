#include "game_state.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

// storing classic 25x25 maze template where 1=wall, 2=pellet, 0=open space
static const int DEFAULT_MAZE[MAZE_ROWS][MAZE_COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1},
    {1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,1,1,2,1},
    {1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1},
    {1,1,1,1,1,2,1,1,1,1,1,0,1,0,1,1,1,1,1,2,1,1,1,1,1},
    {1,1,1,1,1,2,1,0,0,0,0,0,0,0,0,0,0,0,1,2,1,1,1,1,1},
    {1,1,1,1,1,2,1,0,1,1,1,0,0,0,1,1,1,0,1,2,1,1,1,1,1},
    {0,0,0,0,0,2,0,0,1,0,0,0,0,0,0,0,1,0,0,2,0,0,0,0,0},
    {1,1,1,1,1,2,1,0,1,0,0,0,0,0,0,0,1,0,1,2,1,1,1,1,1},
    {1,1,1,1,1,2,1,0,1,1,1,1,1,1,1,1,1,0,1,2,1,1,1,1,1},
    {1,1,1,1,1,2,1,0,0,0,0,0,0,0,0,0,0,0,1,2,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1},
    {1,2,2,2,1,2,2,2,2,2,2,2,0,2,2,2,2,2,2,2,1,2,2,2,1},
    {1,1,1,2,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,2,1,1,1},
    {1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1},
    {1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,1,1,2,1,1,1,1,1,2,1,1,1,2,1,1,1,2,1},
    {1,2,2,2,1,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1,2,2,2,1},
    {1,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// initializing default ghost starting coordinates inside and around the central pen
static const int GHOST_SPAWN_X[MAX_GHOSTS] = {12, 10, 14, 11, 13, 12, 9, 15};
static const int GHOST_SPAWN_Y[MAX_GHOSTS] = {8, 10, 10, 11, 11, 10, 10, 10};

void game_state_reset_ghosts(GameState *state, int num_ghosts) {
    if (!state) {
        return;
    }
    if (num_ghosts < 1) {
        num_ghosts = 1;
    }
    if (num_ghosts > MAX_GHOSTS) {
        num_ghosts = MAX_GHOSTS;
    }
    state->num_ghosts = num_ghosts;

    // configuring each ghost slot with deterministic spawn coordinates and priorities
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        state->ghosts[i].id = i;
        state->ghosts[i].x = GHOST_SPAWN_X[i];
        state->ghosts[i].y = GHOST_SPAWN_Y[i];
        state->ghosts[i].target_x = state->pac_x;
        state->ghosts[i].target_y = state->pac_y;
        state->ghosts[i].dir = (i % 2 == 0) ? DIR_LEFT : DIR_RIGHT;
        state->ghosts[i].base_priority = MAX_GHOSTS - i;
        state->ghosts[i].speed_multiplier = 1;
        state->ghosts[i].active = (i < num_ghosts);
        state->ghosts[i].is_temporary = false;
        state->ghosts[i].remaining_duration_sec = 0.0;
        state->ghosts[i].work_units = 100 + (i * 25);
        state->ghosts[i].delayed_worker_us = 0;
    }
}

void game_state_init(GameState *state, SchedulerType scheduler, int num_ghosts, int budget_us) {
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(GameState));

    // copying the default 25x25 maze into game state
    for (int r = 0; r < MAZE_ROWS; ++r) {
        for (int c = 0; c < MAZE_COLS; ++c) {
            state->maze[r][c] = DEFAULT_MAZE[r][c];
        }
    }
    state->maze_loaded = true;
    state->frame = 0;
    state->pac_x = 12;
    state->pac_y = 16;
    state->pac_dir = DIR_RIGHT;
    state->prev_pac_dir = DIR_RIGHT;
    state->oracle_next_x = 13;
    state->oracle_next_y = 16;
    state->has_oracle_next = false;
    state->score = 0;
    state->lives = 3;
    state->scheduler = (scheduler >= 0 && scheduler < SCHED_COUNT) ? scheduler : SCHED_FCFS;
    state->frame_budget_us = (budget_us > 0) ? budget_us : 4000;
    state->rr_quantum_us = 600;

    game_state_reset_ghosts(state, num_ghosts);
}

bool game_state_load_maze(GameState *state, const char *filepath) {
    if (!state || !filepath || filepath[0] == '\0') {
        return false;
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        return false;
    }

    int parsed[MAZE_ROWS][MAZE_COLS];
    char line[256];
    int row = 0;

    // reading 25 rows of 25 numeric maze cells
    while (row < MAZE_ROWS && fgets(line, sizeof(line), fp) != NULL) {
        int col = 0;
        for (int i = 0; line[i] != '\0' && col < MAZE_COLS; ++i) {
            if (line[i] == '0' || line[i] == '1' || line[i] == '2' || line[i] == '3') {
                parsed[row][col++] = line[i] - '0';
            }
        }
        if (col == MAZE_COLS) {
            row++;
        }
    }
    fclose(fp);

    if (row != MAZE_ROWS) {
        return false;
    }

    for (int r = 0; r < MAZE_ROWS; ++r) {
        for (int c = 0; c < MAZE_COLS; ++c) {
            state->maze[r][c] = parsed[r][c];
        }
    }
    state->maze_loaded = true;
    return true;
}

bool game_state_is_walkable(const GameState *state, int x, int y) {
    if (!state) {
        return false;
    }
    if (x < 0 || x >= MAZE_COLS || y < 0 || y >= MAZE_ROWS) {
        return false;
    }
    return state->maze[y][x] != 1;
}

const char *scheduler_type_name(SchedulerType type) {
    switch (type) {
        case SCHED_FCFS: return "FCFS";
        case SCHED_ROUND_ROBIN: return "ROUND_ROBIN";
        case SCHED_PRIORITY: return "PRIORITY";
        case SCHED_HEURISTIC: return "HEURISTIC";
        case SCHED_ORACLE: return "ORACLE";
        case SCHED_AI: return "AI";
        default: return "UNKNOWN";
    }
}

bool scheduler_type_parse(const char *name, SchedulerType *out_type) {
    if (!name || !out_type) {
        return false;
    }
    char upper[32];
    size_t len = strlen(name);
    if (len == 0 || len >= sizeof(upper)) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        upper[i] = (char)toupper((unsigned char)name[i]);
    }
    upper[len] = '\0';

    if (strcmp(upper, "FCFS") == 0) {
        *out_type = SCHED_FCFS;
        return true;
    }
    if (strcmp(upper, "ROUND_ROBIN") == 0 || strcmp(upper, "RR") == 0) {
        *out_type = SCHED_ROUND_ROBIN;
        return true;
    }
    if (strcmp(upper, "PRIORITY") == 0) {
        *out_type = SCHED_PRIORITY;
        return true;
    }
    if (strcmp(upper, "HEURISTIC") == 0) {
        *out_type = SCHED_HEURISTIC;
        return true;
    }
    if (strcmp(upper, "ORACLE") == 0) {
        *out_type = SCHED_ORACLE;
        return true;
    }
    if (strcmp(upper, "AI") == 0 || strcmp(upper, "AI_SCHEDULER") == 0) {
        *out_type = SCHED_AI;
        return true;
    }
    return false;
}
