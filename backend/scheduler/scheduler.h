#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "../game_state.h"

#define MAX_SLICE_EVENTS 64

// defining a single ghost processing job submitted in a frame
typedef struct {
    int ghost_id;
    int arrival_order;
    int arrival_time_us;
    int burst_time_us;
    int remaining_us;
    int deadline_us;
    int base_priority;
    int distance_to_pacman;
    int oracle_distance;
    int predicted_distance;
    bool is_important;
    bool completed;
    bool deadline_missed;
    int start_time_us;
    int finish_time_us;
    int waiting_time_us;
    int response_time_us;
    int completion_time_us;
} GhostJob;

// recording individual execution slices for gantt timeline visualization
typedef struct {
    int ghost_id;
    int start_us;
    int end_us;
    bool completed;
} ScheduleSlice;

// storing the result of scheduling one frame across active ghost jobs
typedef struct {
    SchedulerType scheduler;
    int num_jobs;
    GhostJob jobs[MAX_GHOSTS];
    int order[MAX_GHOSTS];
    int num_slices;
    ScheduleSlice slices[MAX_SLICE_EVENTS];
    int total_cpu_used_us;
    int frame_budget_us;
    int important_ghost_id;
    bool important_deadline_met;
    int completed_jobs;
    int missed_deadlines;
} ScheduleFrameResult;

// executing scheduling for the current frame and computing job timings
void scheduler_run_frame(GameState *state, ScheduleFrameResult *result);

// building jobs for all active ghosts in the current frame
void scheduler_prepare_jobs(const GameState *state, ScheduleFrameResult *result);

// declaring individual scheduler strategy entry points
void schedule_fcfs(ScheduleFrameResult *result);
void schedule_round_robin(ScheduleFrameResult *result, int quantum_us);
void schedule_priority(ScheduleFrameResult *result);
void schedule_heuristic(const GameState *state, ScheduleFrameResult *result);
void schedule_oracle(const GameState *state, ScheduleFrameResult *result);
void schedule_ai(GameState *state, ScheduleFrameResult *result);

// executing ai logistic regression inference on current pacman state
void ai_predict_pacman_move(GameState *state);

#endif
