#include "scheduler.h"

void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices);

void schedule_fcfs(ScheduleFrameResult *result) {
    if (!result || result->num_jobs <= 0) {
        return;
    }
    int order[MAX_GHOSTS];

    // ordering ghost jobs strictly by arrival order
    for (int i = 0; i < result->num_jobs; ++i) {
        order[i] = i;
    }

    scheduler_finalize_order(result, order);
}
