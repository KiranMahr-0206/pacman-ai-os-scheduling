#include "scheduler.h"

void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices);

void schedule_priority(ScheduleFrameResult *result) {
    if (!result || result->num_jobs <= 0) {
        return;
    }
    int n = result->num_jobs;
    int order[MAX_GHOSTS];

    for (int i = 0; i < n; ++i) {
        order[i] = i;
    }

    // sorting ghost jobs by descending static base priority
    for (int i = 0; i < n - 1; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (result->jobs[order[j]].base_priority > result->jobs[order[i]].base_priority) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    scheduler_finalize_order(result, order);
}
