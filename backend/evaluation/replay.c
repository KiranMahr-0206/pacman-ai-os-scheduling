#include "replay.h"
#include "../ghosts/ghost_worker.h"

#include <string.h>

MetricsSummary replay_run_workload(const WorkloadRecorder *rec, SchedulerType scheduler) {
    MetricsAccumulator acc;
    metrics_init(&acc);

    if (!rec || rec->count <= 0) {
        return metrics_summarize(&acc);
    }

    GameState state;
    int initial_ghosts = rec->frames[0].num_ghosts;
    int initial_budget = rec->frames[0].frame_budget_us;
    game_state_init(&state, scheduler, initial_ghosts, initial_budget);

    // replaying each recorded frame with identical arrival conditions and future oracle positions
    for (int i = 0; i < rec->count; ++i) {
        const RecordedFrame *rf = &rec->frames[i];
        state.frame = rf->frame;
        state.pac_x = rf->pac_x;
        state.pac_y = rf->pac_y;
        state.pac_dir = rf->pac_dir;
        state.prev_pac_dir = rf->prev_pac_dir;
        state.frame_budget_us = rf->frame_budget_us;

        if (i + 1 < rec->count) {
            state.oracle_next_x = rec->frames[i + 1].pac_x;
            state.oracle_next_y = rec->frames[i + 1].pac_y;
            state.has_oracle_next = true;
        } else {
            state.has_oracle_next = false;
        }

        // restoring ghost workload snapshot while letting ghosts advance under scheduler policy
        for (int g = 0; g < MAX_GHOSTS; ++g) {
            if (i == 0) {
                state.ghosts[g].x = rf->ghost_x[g];
                state.ghosts[g].y = rf->ghost_y[g];
            }
            state.ghosts[g].active = (g < rf->num_ghosts);
            state.ghosts[g].work_units = rf->ghost_work_units[g];
            state.ghosts[g].is_temporary = rf->ghost_temp[g];
            state.ghosts[g].speed_multiplier = rf->ghost_temp[g] ? 2 : 1;
        }
        state.num_ghosts = rf->num_ghosts;

        ScheduleFrameResult res;
        scheduler_run_frame(&state, &res);

        // moving ghosts that completed within the frame budget
        for (int j = 0; j < res.num_jobs; ++j) {
            if (res.jobs[j].completed) {
                ghost_worker_execute_job(&state, res.jobs[j].ghost_id, true);
            }
        }

        metrics_record_frame(&acc, &res, &state);
    }

    return metrics_summarize(&acc);
}

void replay_generate_workload(WorkloadRecorder *rec, const char *mode, int num_frames) {
    if (!rec) {
        return;
    }
    recorder_init(rec);
    if (num_frames <= 0) num_frames = 120;
    if (num_frames > MAX_REPLAY_FRAMES) num_frames = MAX_REPLAY_FRAMES;

    int num_ghosts = 3;
    int budget_us = 3500;
    bool boundary = false;

    if (mode && strcmp(mode, "HEAVY") == 0) {
        num_ghosts = 6;
        budget_us = 2600;
    } else if (mode && strcmp(mode, "BOUNDARY") == 0) {
        num_ghosts = 1;
        budget_us = 850;
        boundary = true;
    }

    GameState sim;
    game_state_init(&sim, SCHED_FCFS, num_ghosts, budget_us);
    rec->recording = true;

    static const int DX[4] = {0, 1, 0, -1};
    static const int DY[4] = {-1, 0, 1, 0};

    // generating deterministic pacman patrol along walkable corridors for repeatable experiments
    for (int f = 0; f < num_frames; ++f) {
        sim.frame = f;
        sim.prev_pac_dir = sim.pac_dir;

        int nx = sim.pac_x + DX[sim.pac_dir];
        int ny = sim.pac_y + DY[sim.pac_dir];
        if (!game_state_is_walkable(&sim, nx, ny) || (f % 9 == 0)) {
            for (int offset = 0; offset < 4; ++offset) {
                Direction cand = (Direction)((sim.pac_dir + offset + ((f % 2 == 0) ? 1 : 3)) % 4);
                int cx = sim.pac_x + DX[cand];
                int cy = sim.pac_y + DY[cand];
                if (game_state_is_walkable(&sim, cx, cy)) {
                    sim.pac_dir = cand;
                    nx = cx;
                    ny = cy;
                    break;
                }
            }
        }

        if (game_state_is_walkable(&sim, nx, ny)) {
            sim.pac_x = nx;
            sim.pac_y = ny;
        }

        // injecting a temporary extra ghost event midway in heavy or normal workloads
        if (!boundary && f == num_frames / 2 && sim.num_ghosts < MAX_GHOSTS) {
            int slot = sim.num_ghosts;
            sim.ghosts[slot].active = true;
            sim.ghosts[slot].is_temporary = true;
            sim.ghosts[slot].work_units = 140;
            sim.num_ghosts++;
        }

        recorder_capture_frame(rec, &sim, (f % 35 == 0), (f == num_frames / 2));
    }
    rec->recording = false;
}
