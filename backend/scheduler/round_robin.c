#include "scheduler.h"

void schedule_round_robin(ScheduleFrameResult *result, int quantum_us) {
    if (!result || result->num_jobs <= 0) {
        return;
    }
    if (quantum_us <= 0) {
        quantum_us = 500;
    }

    int n = result->num_jobs;
    int remaining[MAX_GHOSTS];
    int wait_acc[MAX_GHOSTS];
    int last_stop[MAX_GHOSTS];
    bool started[MAX_GHOSTS];
    int finish_order_idx = 0;

    for (int i = 0; i < n; ++i) {
        remaining[i] = result->jobs[i].burst_time_us;
        wait_acc[i] = 0;
        last_stop[i] = result->jobs[i].arrival_time_us;
        started[i] = false;
        result->order[i] = i;
    }

    int current_time = 0;
    int completed = 0;
    result->num_slices = 0;
    result->important_deadline_met = false;

    // cycling through active ghost jobs with a fixed time quantum
    while (completed < n && current_time < result->frame_budget_us) {
        bool progressed = false;

        for (int i = 0; i < n; ++i) {
            if (remaining[i] <= 0) {
                continue;
            }
            if (current_time >= result->frame_budget_us) {
                break;
            }
            if (current_time < result->jobs[i].arrival_time_us) {
                current_time = result->jobs[i].arrival_time_us;
            }
            if (current_time >= result->frame_budget_us) {
                break;
            }

            progressed = true;
            GhostJob *job = &result->jobs[i];

            if (!started[i]) {
                started[i] = true;
                job->start_time_us = current_time;
                job->response_time_us = current_time - job->arrival_time_us;
            }
            if (current_time > last_stop[i]) {
                wait_acc[i] += (current_time - last_stop[i]);
            }

            int slice = remaining[i] < quantum_us ? remaining[i] : quantum_us;
            int budget_left = result->frame_budget_us - current_time;
            if (slice > budget_left) {
                slice = budget_left;
            }

            int slice_start = current_time;
            current_time += slice;
            remaining[i] -= slice;
            last_stop[i] = current_time;

            bool finished_now = (remaining[i] <= 0);
            if (result->num_slices < MAX_SLICE_EVENTS) {
                result->slices[result->num_slices++] = (ScheduleSlice){
                    .ghost_id = job->ghost_id,
                    .start_us = slice_start,
                    .end_us = current_time,
                    .completed = finished_now
                };
            }

            if (finished_now) {
                completed++;
                job->completed = true;
                job->deadline_missed = false;
                job->remaining_us = 0;
                job->finish_time_us = current_time;
                job->waiting_time_us = wait_acc[i];
                job->completion_time_us = current_time - job->arrival_time_us;
                result->order[finish_order_idx++] = i;
                if (job->is_important) {
                    result->important_deadline_met = true;
                }
            }
        }

        if (!progressed) {
            break;
        }
    }

    // marking unfinished jobs as deadline misses when frame budget runs out
    result->completed_jobs = completed;
    result->missed_deadlines = 0;
    for (int i = 0; i < n; ++i) {
        if (!result->jobs[i].completed) {
            result->jobs[i].remaining_us = remaining[i];
            result->jobs[i].deadline_missed = true;
            result->jobs[i].finish_time_us = result->frame_budget_us;
            result->jobs[i].waiting_time_us = wait_acc[i] + (result->frame_budget_us - last_stop[i]);
            result->jobs[i].completion_time_us = result->frame_budget_us - result->jobs[i].arrival_time_us;
            result->missed_deadlines++;
            if (finish_order_idx < n) {
                result->order[finish_order_idx++] = i;
            }
        }
    }
    result->total_cpu_used_us = current_time;
}
