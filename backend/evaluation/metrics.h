#ifndef METRICS_H
#define METRICS_H

#include "../scheduler/scheduler.h"

// accumulating os scheduling performance statistics across frames
typedef struct {
    int total_frames;
    int total_jobs;
    int completed_jobs;
    int deadline_misses;
    int important_frames;
    int important_deadlines_met;
    double sum_waiting_us;
    double sum_response_us;
    double sum_completion_us;
    double sum_cpu_used_us;
    double sum_budget_us;
    double sum_ai_inference_us;
    int ai_predictions_total;
    int ai_predictions_correct;
} MetricsAccumulator;

typedef struct {
    double avg_waiting_time_us;
    double avg_response_time_us;
    double avg_completion_time_us;
    double important_deadline_success_rate;
    double deadline_miss_rate;
    double cpu_utilization_pct;
    double ai_prediction_accuracy_pct;
    double avg_ai_inference_time_us;
} MetricsSummary;

// resetting metrics accumulator before a run or replay
void metrics_init(MetricsAccumulator *acc);

// recording one scheduled frame result into the accumulator
void metrics_record_frame(MetricsAccumulator *acc, const ScheduleFrameResult *res, const GameState *state);

// computing aggregated performance metrics from accumulated counts
MetricsSummary metrics_summarize(const MetricsAccumulator *acc);

#endif
