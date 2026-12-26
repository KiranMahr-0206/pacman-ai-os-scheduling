#ifndef RECORDER_H
#define RECORDER_H

#include "../game_state.h"

// recording a single frame snapshot for deterministic workload replay
typedef struct {
    int frame;
    int pac_x;
    int pac_y;
    Direction pac_dir;
    Direction prev_pac_dir;
    int num_ghosts;
    int ghost_x[MAX_GHOSTS];
    int ghost_y[MAX_GHOSTS];
    int ghost_work_units[MAX_GHOSTS];
    bool ghost_temp[MAX_GHOSTS];
    int frame_budget_us;
    bool bonus_event;
    bool red_event;
} RecordedFrame;

typedef struct {
    RecordedFrame frames[MAX_REPLAY_FRAMES];
    int count;
    bool recording;
} WorkloadRecorder;

// initializing workload recorder state
void recorder_init(WorkloadRecorder *rec);

// starting or clearing an active recording session
void recorder_start(WorkloadRecorder *rec);

// appending current frame snapshot to the recording buffer
bool recorder_capture_frame(WorkloadRecorder *rec, const GameState *state, bool bonus_event, bool red_event);

// saving recorded workload frames to a csv log file
bool recorder_save_csv(const WorkloadRecorder *rec, const char *filepath);

// loading recorded workload frames from a csv log file
bool recorder_load_csv(WorkloadRecorder *rec, const char *filepath);

#endif
