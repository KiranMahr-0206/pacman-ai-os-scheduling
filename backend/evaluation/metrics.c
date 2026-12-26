#include "metrics.h"

#include <string.h>

void metrics_init(MetricsAccumulator *acc) {
    if (!acc) {
        return;
    }
    memset(acc, 0, sizeof(MetricsAccumulator));
}

void metrics_record_frame(MetricsAccumulator *acc, const ScheduleFrameResult *res, const GameState *state) {
    if (!acc || !res) {
        return;
    }
    acc->total_frames++;
    acc->sum_cpu_used_us += (double)res->total_cpu_used_us;
    acc->sum_budget_us += (double)res->frame_budget_us;

    if (res->num_jobs > 0) {
        acc->important_frames++;
        if (res->important_deadline_met) {
            acc->important_deadlines_met++;
        }
    }

    // accumulating per-job waiting, response, and completion times
    for (int i = 0; i < res->num_jobs; ++i) {
        const GhostJob *job = &res->jobs[i];
        acc->total_jobs++;
        acc->sum_waiting_us += (double)job->waiting_time_us;
        acc->sum_response_us += (double)job->response_time_us;
        acc->sum_completion_us += (double)job->completion_time_us;
        if (job->completed) {
            acc->completed_jobs++;
        } else {
            acc->deadline_misses++;
        }
    }

    if (state && state->scheduler == SCHED_AI) {
        acc->sum_ai_inference_us += state->ai_info.inference_time_us;
        acc->ai_predictions_total = state->ai_info.total_predictions;
        acc->ai_predictions_correct = state->ai_info.correct_predictions;
    }
}

MetricsSummary metrics_summarize(const MetricsAccumulator *acc) {
    MetricsSummary s;
    memset(&s, 0, sizeof(s));
    if (!acc) {
        return s;
    }

    if (acc->total_jobs > 0) {
        s.avg_waiting_time_us = acc->sum_waiting_us / (double)acc->total_jobs;
        s.avg_response_time_us = acc->sum_response_us / (double)acc->total_jobs;
        s.avg_completion_time_us = acc->sum_completion_us / (double)acc->total_jobs;
        s.deadline_miss_rate = ((double)acc->deadline_misses / (double)acc->total_jobs) * 100.0;
    }
    if (acc->important_frames > 0) {
        s.important_deadline_success_rate =
            ((double)acc->important_deadlines_met / (double)acc->important_frames) * 100.0;
    }
    if (acc->sum_budget_us > 0.0) {
        s.cpu_utilization_pct = (acc->sum_cpu_used_us / acc->sum_budget_us) * 100.0;
    }
    if (acc->total_frames > 0) {
        s.avg_ai_inference_time_us = acc->sum_ai_inference_us / (double)acc->total_frames;
    }
    if (acc->ai_predictions_total > 0) {
        s.ai_prediction_accuracy_pct =
            ((double)acc->ai_predictions_correct / (double)acc->ai_predictions_total) * 100.0;
    }
    return s;
}
