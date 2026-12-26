#include "scheduler.h"

#include <stdlib.h>

void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices);

void schedule_heuristic(const GameState *state, ScheduleFrameResult *result) {
    if (!state || !result || result->num_jobs <= 0) {
        return;
    }
    int n = result->num_jobs;
    int order[MAX_GHOSTS];

    for (int i = 0; i < n; ++i) {
        order[i] = i;
    }

    // sorting ghost jobs by shortest current manhattan distance to pacman
    for (int i = 0; i < n - 1; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int da = result->jobs[order[i]].distance_to_pacman;
            int db = result->jobs[order[j]].distance_to_pacman;
            if (db < da) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    scheduler_finalize_order(result, order);
}
