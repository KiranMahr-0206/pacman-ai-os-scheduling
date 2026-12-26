#include "scheduler.h"

#include <stdlib.h>
#include <string.h>

// computing manhattan distance between two maze coordinates
static int manhattan_dist(int x1, int y1, int x2, int y2) {
    return abs(x1 - x2) + abs(y1 - y2);
}

void scheduler_prepare_jobs(const GameState *state, ScheduleFrameResult *result) {
    if (!state || !result) {
        return;
    }
    memset(result, 0, sizeof(ScheduleFrameResult));
    result->scheduler = state->scheduler;
    result->frame_budget_us = state->frame_budget_us;
    result->important_ghost_id = -1;

    int min_dist = 1000000;
    int job_idx = 0;

    // constructing one scheduling job per active ghost
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        if (!state->ghosts[i].active) {
            continue;
        }
        const GhostState *g = &state->ghosts[i];
        GhostJob *job = &result->jobs[job_idx];
        int dist = manhattan_dist(g->x, g->y, state->pac_x, state->pac_y);

        job->ghost_id = g->id;
        job->arrival_order = job_idx;
        // staggering arrival slightly to reflect realistic worker submission order
        job->arrival_time_us = job_idx * 40;
        // scaling burst time by workload complexity, temporary speed, and optional delay
        int base_burst = 450 + (g->work_units * 3);
        if (g->is_temporary) {
            base_burst += 120;
        }
        base_burst += g->delayed_worker_us;

        job->burst_time_us = base_burst;
        job->remaining_us = base_burst;
        job->deadline_us = state->frame_budget_us;
        job->base_priority = g->base_priority + (g->is_temporary ? 3 : 0);
        job->distance_to_pacman = dist;
        job->oracle_distance = dist;
        job->predicted_distance = dist;
        job->is_important = false;
        job->completed = false;
        job->deadline_missed = false;
        job->start_time_us = -1;
        job->finish_time_us = -1;
        job->waiting_time_us = 0;
        job->response_time_us = state->frame_budget_us;
        job->completion_time_us = state->frame_budget_us;

        if (dist < min_dist) {
            min_dist = dist;
            result->important_ghost_id = g->id;
        }
        job_idx++;
    }

    result->num_jobs = job_idx;

    // marking the closest ghost to pacman as the critical deadline job
    for (int i = 0; i < result->num_jobs; ++i) {
        if (result->jobs[i].ghost_id == result->important_ghost_id) {
            result->jobs[i].is_important = true;
        }
    }
}

// finalizing job completion metrics after an ordering is chosen
void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices) {
    int current_time = 0;
    result->completed_jobs = 0;
    result->missed_deadlines = 0;
    result->important_deadline_met = false;
    result->num_slices = 0;

    for (int k = 0; k < result->num_jobs; ++k) {
        int idx = ordered_indices[k];
        result->order[k] = idx;
        GhostJob *job = &result->jobs[idx];

        if (current_time < job->arrival_time_us) {
            current_time = job->arrival_time_us;
        }

        // checking if remaining budget can complete the ghost job before deadline
        if (current_time >= result->frame_budget_us) {
            job->completed = false;
            job->deadline_missed = true;
            job->waiting_time_us = result->frame_budget_us - job->arrival_time_us;
            job->response_time_us = result->frame_budget_us - job->arrival_time_us;
            job->completion_time_us = result->frame_budget_us;
            result->missed_deadlines++;
            continue;
        }

        job->start_time_us = current_time;
        job->response_time_us = current_time - job->arrival_time_us;
        job->waiting_time_us = current_time - job->arrival_time_us;

        int end_time = current_time + job->burst_time_us;
        if (end_time <= result->frame_budget_us) {
            job->finish_time_us = end_time;
            job->completion_time_us = end_time - job->arrival_time_us;
            job->remaining_us = 0;
            job->completed = true;
            job->deadline_missed = false;
            result->completed_jobs++;
            if (job->is_important) {
                result->important_deadline_met = true;
            }
            if (result->num_slices < MAX_SLICE_EVENTS) {
                result->slices[result->num_slices++] = (ScheduleSlice){
                    .ghost_id = job->ghost_id,
                    .start_us = current_time,
                    .end_us = end_time,
                    .completed = true
                };
            }
            current_time = end_time;
        } else {
            // recording partial progress before frame processing budget expires
            int executed = result->frame_budget_us - current_time;
            job->remaining_us = job->burst_time_us - executed;
            job->finish_time_us = result->frame_budget_us;
            job->completion_time_us = result->frame_budget_us - job->arrival_time_us;
            job->completed = false;
            job->deadline_missed = true;
            result->missed_deadlines++;
            if (result->num_slices < MAX_SLICE_EVENTS) {
                result->slices[result->num_slices++] = (ScheduleSlice){
                    .ghost_id = job->ghost_id,
                    .start_us = current_time,
                    .end_us = result->frame_budget_us,
                    .completed = false
                };
            }
            current_time = result->frame_budget_us;
        }
    }

    result->total_cpu_used_us = current_time;
}

void scheduler_run_frame(GameState *state, ScheduleFrameResult *result) {
    if (!state || !result) {
        return;
    }

    scheduler_prepare_jobs(state, result);
    if (result->num_jobs == 0) {
        return;
    }

    // dispatching to the selected os scheduling algorithm
    switch (state->scheduler) {
        case SCHED_FCFS:
            schedule_fcfs(result);
            break;
        case SCHED_ROUND_ROBIN:
            schedule_round_robin(result, state->rr_quantum_us);
            break;
        case SCHED_PRIORITY:
            schedule_priority(result);
            break;
        case SCHED_HEURISTIC:
            schedule_heuristic(state, result);
            break;
        case SCHED_ORACLE:
            schedule_oracle(state, result);
            break;
        case SCHED_AI:
            schedule_ai(state, result);
            break;
        default:
            schedule_fcfs(result);
            break;
    }
}
