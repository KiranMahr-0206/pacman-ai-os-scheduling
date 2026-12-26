#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdbool.h>
#include <stdint.h>

#define MAZE_ROWS 25
#define MAZE_COLS 25
#define MAX_GHOSTS 8
#define MAX_REPLAY_FRAMES 2048

// defining movement directions shared across backend modules
typedef enum {
    DIR_UP = 0,
    DIR_RIGHT = 1,
    DIR_DOWN = 2,
    DIR_LEFT = 3,
    DIR_NONE = 4
} Direction;

// defining supported scheduling algorithms
typedef enum {
    SCHED_FCFS = 0,
    SCHED_ROUND_ROBIN = 1,
    SCHED_PRIORITY = 2,
    SCHED_HEURISTIC = 3,
    SCHED_ORACLE = 4,
    SCHED_AI = 5,
    SCHED_COUNT = 6
} SchedulerType;

// defining ghost entity state
typedef struct {
    int id;
    int x;
    int y;
    int target_x;
    int target_y;
    Direction dir;
    int base_priority;
    int speed_multiplier;
    bool active;
    bool is_temporary;
    double remaining_duration_sec;
    int work_units;
    int delayed_worker_us;
} GhostState;

// defining special power-up state
typedef struct {
    bool bonus_active;
    int bonus_x;
    int bonus_y;
    double bonus_ttl_sec;
    bool red_active;
    int red_x;
    int red_y;
    double red_ttl_sec;
    int extra_ghost_count;
} PowerupState;

// defining ai prediction telemetry for a frame
typedef struct {
    Direction predicted_dir;
    int predicted_x;
    int predicted_y;
    double class_probs[4];
    double inference_time_us;
    bool prediction_correct;
    int total_predictions;
    int correct_predictions;
} AIPredictionInfo;

// defining complete shared game state
typedef struct {
    int frame;
    int maze[MAZE_ROWS][MAZE_COLS];
    bool maze_loaded;
    int pac_x;
    int pac_y;
    Direction pac_dir;
    Direction prev_pac_dir;
    int oracle_next_x;
    int oracle_next_y;
    bool has_oracle_next;
    int score;
    int lives;
    int num_ghosts;
    GhostState ghosts[MAX_GHOSTS];
    SchedulerType scheduler;
    int frame_budget_us;
    int rr_quantum_us;
    PowerupState powerups;
    AIPredictionInfo ai_info;
} GameState;

// initializing game state with default 25x25 maze and ghost positions
void game_state_init(GameState *state, SchedulerType scheduler, int num_ghosts, int budget_us);

// loading maze layout from a text file with validation
bool game_state_load_maze(GameState *state, const char *filepath);

// checking whether a maze coordinate is walkable
bool game_state_is_walkable(const GameState *state, int x, int y);

// resetting ghosts to starting positions without clearing maze layout
void game_state_reset_ghosts(GameState *state, int num_ghosts);

// converting scheduler enum to readable string name
const char *scheduler_type_name(SchedulerType type);

// parsing scheduler string into enum with validation
bool scheduler_type_parse(const char *name, SchedulerType *out_type);

#endif
