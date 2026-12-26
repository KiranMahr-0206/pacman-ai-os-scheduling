#include "backend_server.h"
#include "evaluation/replay.h"
#include "powerups/powerups.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// formatting a plain-text error message for invalid commands or faults
static void format_error_msg(char *out, size_t max_len, const char *msg) {
    snprintf(out, max_len, "ERROR|message=%s", msg ? msg : "unknown error");
}

// formatting a structured pipe-delimited frame result for the python frontend
static void format_frame_msg(const BackendServer *server, const ScheduleFrameResult *res, char *out, size_t max_len) {
    const GameState *st = &server->state;
    MetricsSummary sum = metrics_summarize(&server->metrics);

    int pos = snprintf(
        out, max_len,
        "FRAME_RESULT|frame=%d|scheduler=%s|pac=%d,%d,%d|score=%d|num_ghosts=%d|"
        "budget_us=%d|cpu_used_us=%d|imp_ghost=%d|imp_met=%d|"
        "ai=%d,%d,%d,%.3f,%.4f,%.4f,%.4f,%.4f,%.2f|"
        "metrics=%.2f,%.2f,%.2f,%.2f,%.2f,%.2f|ghosts=",
        st->frame, scheduler_type_name(st->scheduler),
        st->pac_x, st->pac_y, (int)st->pac_dir,
        st->score, st->num_ghosts,
        res->frame_budget_us, res->total_cpu_used_us,
        res->important_ghost_id, res->important_deadline_met ? 1 : 0,
        (int)st->ai_info.predicted_dir, st->ai_info.predicted_x, st->ai_info.predicted_y,
        st->ai_info.inference_time_us,
        st->ai_info.class_probs[0], st->ai_info.class_probs[1],
        st->ai_info.class_probs[2], st->ai_info.class_probs[3],
        sum.ai_prediction_accuracy_pct,
        sum.avg_waiting_time_us, sum.avg_response_time_us, sum.avg_completion_time_us,
        sum.important_deadline_success_rate, sum.deadline_miss_rate, sum.cpu_utilization_pct
    );

    bool first_ghost = true;
    for (int i = 0; i < MAX_GHOSTS && pos < (int)max_len - 256; ++i) {
        if (!st->ghosts[i].active) {
            continue;
        }
        const GhostState *g = &st->ghosts[i];
        pos += snprintf(
            out + pos, max_len - (size_t)pos,
            "%s%d:%d:%d:%d:%d:%.2f:%d",
            first_ghost ? "" : ";",
            g->id, g->x, g->y, (int)g->dir,
            g->is_temporary ? 1 : 0,
            g->remaining_duration_sec, g->speed_multiplier
        );
        first_ghost = false;
    }

    pos += snprintf(out + pos, max_len - (size_t)pos, "|slices=");
    for (int s = 0; s < res->num_slices && pos < (int)max_len - 128; ++s) {
        const ScheduleSlice *sl = &res->slices[s];
        pos += snprintf(
            out + pos, max_len - (size_t)pos,
            "%s%d:%d:%d:%d",
            (s == 0) ? "" : ";",
            sl->ghost_id, sl->start_us, sl->end_us, sl->completed ? 1 : 0
        );
    }

    pos += snprintf(out + pos, max_len - (size_t)pos, "|jobs=");
    for (int j = 0; j < res->num_jobs && pos < (int)max_len - 160; ++j) {
        const GhostJob *jb = &res->jobs[j];
        pos += snprintf(
            out + pos, max_len - (size_t)pos,
            "%s%d:%d:%d:%d:%d:%d:%d:%d:%d",
            (j == 0) ? "" : ";",
            jb->ghost_id, jb->burst_time_us, jb->waiting_time_us, jb->response_time_us,
            jb->completion_time_us, jb->distance_to_pacman,
            jb->completed ? 1 : 0,
            jb->deadline_missed ? 1 : 0,
            jb->is_important ? 1 : 0
        );
    }
}

bool backend_server_init(BackendServer *server, int read_fd, int write_fd) {
    if (!server) {
        return false;
    }
    memset(server, 0, sizeof(BackendServer));
    game_state_init(&server->state, SCHED_FCFS, 3, 3500);
    metrics_init(&server->metrics);
    recorder_init(&server->recorder);
    pipe_channel_attach(&server->ipc, read_fd, write_fd);

    if (!thread_manager_init(&server->threads, &server->state)) {
        return false;
    }
    server->running = true;
    return true;
}

bool backend_server_handle_command(BackendServer *server, const char *line, char *out_msg, size_t out_max) {
    if (!server || !line || !out_msg || out_max < 64) {
        return false;
    }

    char cmd[64] = {0};
    if (sscanf(line, "%63s", cmd) != 1) {
        format_error_msg(out_msg, out_max, "empty command");
        return true;
    }

    if (strcmp(cmd, "PING") == 0) {
        snprintf(out_msg, out_max, "PONG");
        return true;
    }

    if (strcmp(cmd, "QUIT") == 0) {
        server->running = false;
        snprintf(out_msg, out_max, "BYE");
        return true;
    }

    if (strcmp(cmd, "INIT") == 0) {
        char sched_name[32] = {0};
        int num_ghosts = 3;
        int budget_us = 3500;
        if (sscanf(line, "INIT %31s %d %d", sched_name, &num_ghosts, &budget_us) < 1) {
            format_error_msg(out_msg, out_max, "invalid INIT arguments");
            return true;
        }
        SchedulerType stype;
        if (!scheduler_type_parse(sched_name, &stype)) {
            format_error_msg(out_msg, out_max, "unknown scheduler type");
            return true;
        }
        if (num_ghosts < 1 || num_ghosts > MAX_GHOSTS || budget_us < 100) {
            format_error_msg(out_msg, out_max, "invalid ghost count or budget");
            return true;
        }

        thread_manager_shutdown(&server->threads);
        game_state_init(&server->state, stype, num_ghosts, budget_us);
        metrics_init(&server->metrics);
        if (!thread_manager_init(&server->threads, &server->state)) {
            format_error_msg(out_msg, out_max, "failed to initialize worker threads");
            return true;
        }

        ScheduleFrameResult empty_res;
        scheduler_prepare_jobs(&server->state, &empty_res);
        format_frame_msg(server, &empty_res, out_msg, out_max);
        return true;
    }

    if (strcmp(cmd, "SET_SCHEDULER") == 0) {
        char sched_name[32] = {0};
        if (sscanf(line, "SET_SCHEDULER %31s", sched_name) != 1) {
            format_error_msg(out_msg, out_max, "missing scheduler name");
            return true;
        }
        SchedulerType stype;
        if (!scheduler_type_parse(sched_name, &stype)) {
            format_error_msg(out_msg, out_max, "invalid scheduler selection");
            return true;
        }
        sync_lock_state(&server->threads.sync);
        server->state.scheduler = stype;
        sync_unlock_state(&server->threads.sync);
        snprintf(out_msg, out_max, "SCHEDULER_SET|scheduler=%s", scheduler_type_name(stype));
        return true;
    }

    if (strcmp(cmd, "SET_BUDGET") == 0) {
        int budget_us = 0;
        if (sscanf(line, "SET_BUDGET %d", &budget_us) != 1 || budget_us < 100) {
            format_error_msg(out_msg, out_max, "invalid budget value");
            return true;
        }
        sync_lock_state(&server->threads.sync);
        server->state.frame_budget_us = budget_us;
        sync_unlock_state(&server->threads.sync);
        snprintf(out_msg, out_max, "BUDGET_SET|budget_us=%d", budget_us);
        return true;
    }

    if (strcmp(cmd, "SET_DELAY") == 0) {
        int gid = -1, delay_us = 0;
        if (sscanf(line, "SET_DELAY %d %d", &gid, &delay_us) != 2 || gid < 0 || gid >= MAX_GHOSTS || delay_us < 0) {
            format_error_msg(out_msg, out_max, "invalid delay arguments");
            return true;
        }
        sync_lock_state(&server->threads.sync);
        server->state.ghosts[gid].delayed_worker_us = delay_us;
        sync_unlock_state(&server->threads.sync);
        snprintf(out_msg, out_max, "DELAY_SET|ghost_id=%d|delay_us=%d", gid, delay_us);
        return true;
    }

    if (strcmp(cmd, "LOAD_MAZE") == 0) {
        char path[256] = {0};
        if (sscanf(line, "LOAD_MAZE %255s", path) != 1) {
            format_error_msg(out_msg, out_max, "missing maze file path");
            return true;
        }
        sync_lock_state(&server->threads.sync);
        bool ok = game_state_load_maze(&server->state, path);
        sync_unlock_state(&server->threads.sync);
        if (!ok) {
            format_error_msg(out_msg, out_max, "missing or invalid maze file");
            return true;
        }
        snprintf(out_msg, out_max, "MAZE_LOADED|path=%s", path);
        return true;
    }

    if (strcmp(cmd, "POWERUP") == 0) {
        char ptype[32] = {0};
        if (sscanf(line, "POWERUP %31s", ptype) != 1) {
            format_error_msg(out_msg, out_max, "missing powerup type");
            return true;
        }
        if (strcmp(ptype, "BONUS") == 0) {
            sync_lock_state(&server->threads.sync);
            powerups_collect_bonus(&server->state);
            int score = server->state.score;
            sync_unlock_state(&server->threads.sync);
            snprintf(out_msg, out_max, "POWERUP_ACK|powerup=BONUS|score=%d", score);
            return true;
        }
        if (strcmp(ptype, "RED") == 0) {
            sync_lock_state(&server->threads.sync);
            bool spawned = powerups_collect_red(&server->state, &server->threads);
            int count = server->state.num_ghosts;
            sync_unlock_state(&server->threads.sync);
            snprintf(out_msg, out_max,
                     "POWERUP_ACK|powerup=RED|spawned=%d|num_ghosts=%d",
                     spawned ? 1 : 0, count);
            return true;
        }
        format_error_msg(out_msg, out_max, "unknown powerup type");
        return true;
    }

    if (strcmp(cmd, "STATE") == 0) {
        int frame = 0, px = 0, py = 0, pdir = 4, prev_dir = 4, score = 0;
        double dt_ms = 120.0;
        int parsed = sscanf(line, "STATE %d %d %d %d %d %d %lf",
                            &frame, &px, &py, &pdir, &prev_dir, &score, &dt_ms);
        if (parsed < 6 || px < 0 || px >= MAZE_COLS || py < 0 || py >= MAZE_ROWS ||
            pdir < 0 || pdir > 4 || prev_dir < 0 || prev_dir > 4) {
            format_error_msg(out_msg, out_max, "invalid STATE payload");
            return true;
        }

        sync_lock_state(&server->threads.sync);
        server->state.frame = frame;
        server->state.pac_x = px;
        server->state.pac_y = py;
        server->state.pac_dir = (Direction)pdir;
        server->state.prev_pac_dir = (Direction)prev_dir;
        if (score > server->state.score) {
            server->state.score = score;
        }
        powerups_update(&server->state, &server->threads, dt_ms / 1000.0);

        ScheduleFrameResult sched_res;
        scheduler_run_frame(&server->state, &sched_res);
        sync_unlock_state(&server->threads.sync);

        // executing ghost worker pathfinding threads according to scheduler output
        thread_manager_dispatch_frame(&server->threads, &sched_res);

        sync_lock_state(&server->threads.sync);
        metrics_record_frame(&server->metrics, &sched_res, &server->state);
        if (server->recorder.recording) {
            recorder_capture_frame(&server->recorder, &server->state, false, false);
        }
        format_frame_msg(server, &sched_res, out_msg, out_max);
        sync_unlock_state(&server->threads.sync);
        return true;
    }

    if (strcmp(cmd, "RECORD_START") == 0) {
        recorder_start(&server->recorder);
        snprintf(out_msg, out_max, "RECORDING_STARTED");
        return true;
    }

    if (strcmp(cmd, "RECORD_STOP") == 0) {
        char path[256] = "data/game_logs/session.csv";
        sscanf(line, "RECORD_STOP %255s", path);
        server->recorder.recording = false;
        bool saved = recorder_save_csv(&server->recorder, path);
        snprintf(out_msg, out_max,
                 "RECORDING_STOPPED|frames=%d|saved=%d|path=%s",
                 server->recorder.count, saved ? 1 : 0, path);
        return true;
    }

    if (strcmp(cmd, "BENCHMARK") == 0) {
        char mode[32] = "NORMAL";
        int num_frames = 120;
        sscanf(line, "BENCHMARK %31s %d", mode, &num_frames);

        WorkloadRecorder bench_rec;
        replay_generate_workload(&bench_rec, mode, num_frames);

        int pos = snprintf(out_msg, out_max, "BENCHMARK_RESULT|mode=%s|frames=%d|rows=", mode, bench_rec.count);
        for (int s = 0; s < SCHED_COUNT; ++s) {
            MetricsSummary ms = replay_run_workload(&bench_rec, (SchedulerType)s);
            pos += snprintf(
                out_msg + pos, out_max - (size_t)pos,
                "%s%s:%.2f:%.2f:%.2f:%.2f:%.2f:%.2f:%.2f:%.3f",
                (s == 0) ? "" : ";",
                scheduler_type_name((SchedulerType)s),
                ms.avg_waiting_time_us, ms.avg_response_time_us, ms.avg_completion_time_us,
                ms.important_deadline_success_rate, ms.deadline_miss_rate, ms.cpu_utilization_pct,
                ms.ai_prediction_accuracy_pct, ms.avg_ai_inference_time_us
            );
        }
        return true;
    }

    if (strcmp(cmd, "REPLAY") == 0) {
        char path[256] = {0};
        char sched_name[32] = "FCFS";
        if (sscanf(line, "REPLAY %255s %31s", path, sched_name) < 1) {
            format_error_msg(out_msg, out_max, "missing replay file path");
            return true;
        }
        SchedulerType stype;
        if (!scheduler_type_parse(sched_name, &stype)) {
            format_error_msg(out_msg, out_max, "invalid replay scheduler");
            return true;
        }
        WorkloadRecorder loaded;
        if (!recorder_load_csv(&loaded, path)) {
            format_error_msg(out_msg, out_max, "failed to load replay csv");
            return true;
        }
        MetricsSummary ms = replay_run_workload(&loaded, stype);
        snprintf(
            out_msg, out_max,
            "REPLAY_RESULT|scheduler=%s|frames=%d|avg_wait=%.2f|avg_resp=%.2f|"
            "avg_comp=%.2f|imp_succ=%.2f|miss_rate=%.2f|cpu_util=%.2f|ai_acc=%.2f|ai_inf=%.3f",
            scheduler_type_name(stype), loaded.count,
            ms.avg_waiting_time_us, ms.avg_response_time_us, ms.avg_completion_time_us,
            ms.important_deadline_success_rate, ms.deadline_miss_rate, ms.cpu_utilization_pct,
            ms.ai_prediction_accuracy_pct, ms.avg_ai_inference_time_us
        );
        return true;
    }

    format_error_msg(out_msg, out_max, "unrecognized command");
    return true;
}

int backend_server_run(BackendServer *server) {
    if (!server) {
        return 1;
    }
    char in_buf[1024];
    char out_buf[8192];

    while (server->running) {
        int n = pipe_channel_read_line(&server->ipc, in_buf, sizeof(in_buf));
        if (n == 0) {
            // closing cleanly when parent pipe closes
            break;
        }
        if (n < 0) {
            format_error_msg(out_buf, sizeof(out_buf), "pipe read error");
            pipe_channel_write_line(&server->ipc, out_buf);
            break;
        }
        if (in_buf[0] == '\0') {
            continue;
        }

        backend_server_handle_command(server, in_buf, out_buf, sizeof(out_buf));
        if (!pipe_channel_write_line(&server->ipc, out_buf)) {
            break;
        }
    }
    return 0;
}

void backend_server_shutdown(BackendServer *server) {
    if (!server) {
        return;
    }
    thread_manager_shutdown(&server->threads);
    pipe_channel_close(&server->ipc);
    server->running = false;
}
