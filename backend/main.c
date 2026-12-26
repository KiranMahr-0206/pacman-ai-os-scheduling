#include "backend_server.h"
#include "evaluation/replay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// running the pacman c backend in interactive pipe mode or csv benchmark cli mode
int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "--benchmark") == 0) {
        const char *mode = (argc >= 3) ? argv[2] : "NORMAL";
        int frames = (argc >= 4) ? atoi(argv[3]) : 120;
        if (frames <= 0) frames = 120;

        WorkloadRecorder rec;
        replay_generate_workload(&rec, mode, frames);

        printf("mode,frames,scheduler,avg_wait_us,avg_response_us,avg_completion_us,"
               "important_success_pct,miss_rate_pct,cpu_util_pct,ai_accuracy_pct,ai_inference_us\n");
        for (int s = 0; s < SCHED_COUNT; ++s) {
            MetricsSummary ms = replay_run_workload(&rec, (SchedulerType)s);
            printf(
                "%s,%d,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f\n",
                mode, rec.count, scheduler_type_name((SchedulerType)s),
                ms.avg_waiting_time_us, ms.avg_response_time_us, ms.avg_completion_time_us,
                ms.important_deadline_success_rate, ms.deadline_miss_rate, ms.cpu_utilization_pct,
                ms.ai_prediction_accuracy_pct, ms.avg_ai_inference_time_us
            );
        }
        return 0;
    }

    BackendServer server;
    if (!backend_server_init(&server, STDIN_FILENO, STDOUT_FILENO)) {
        fprintf(stderr, "failed to initialize pacman backend server\n");
        return 1;
    }

    int rc = backend_server_run(&server);
    backend_server_shutdown(&server);
    return rc;
}
