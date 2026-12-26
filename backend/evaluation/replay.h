#ifndef REPLAY_H
#define REPLAY_H

#include "metrics.h"
#include "recorder.h"

// replaying a recorded workload under a chosen scheduling algorithm
MetricsSummary replay_run_workload(const WorkloadRecorder *rec, SchedulerType scheduler);

// generating a synthetic workload for normal, heavy, or boundary testing
void replay_generate_workload(WorkloadRecorder *rec, const char *mode, int num_frames);

#endif
