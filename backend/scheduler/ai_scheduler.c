#include "scheduler.h"
#include "../../ai/model_weights.h"

#include <math.h>
#include <stdlib.h>
#include <time.h>

void scheduler_finalize_order(ScheduleFrameResult *result, const int *ordered_indices);

// reading monotonic clock in microseconds for inference timing
static double now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
}

void ai_predict_pacman_move(GameState *state) {
    if (!state) {
        return;
    }
    double t0 = now_us();

    // extracting normalized position, momentum, and open corridor features
    double prev_dx = 0.0;
    double prev_dy = 0.0;
    if (state->prev_pac_dir == DIR_RIGHT) prev_dx = 1.0;
    else if (state->prev_pac_dir == DIR_LEFT) prev_dx = -1.0;
    else if (state->prev_pac_dir == DIR_DOWN) prev_dy = 1.0;
    else if (state->prev_pac_dir == DIR_UP) prev_dy = -1.0;

    double features[AI_NUM_FEATURES] = {
        (double)state->pac_x / (double)(MAZE_COLS - 1),
        (double)state->pac_y / (double)(MAZE_ROWS - 1),
        prev_dx,
        prev_dy,
        game_state_is_walkable(state, state->pac_x, state->pac_y - 1) ? 1.0 : 0.0,
        game_state_is_walkable(state, state->pac_x + 1, state->pac_y) ? 1.0 : 0.0,
        game_state_is_walkable(state, state->pac_x, state->pac_y + 1) ? 1.0 : 0.0,
        game_state_is_walkable(state, state->pac_x - 1, state->pac_y) ? 1.0 : 0.0
    };

    double logits[AI_NUM_CLASSES];
    double max_logit = -1e9;
    for (int c = 0; c < AI_NUM_CLASSES; ++c) {
        double sum = AI_MODEL_BIAS[c];
        for (int f = 0; f < AI_NUM_FEATURES; ++f) {
            sum += AI_MODEL_WEIGHTS[c][f] * features[f];
        }
        logits[c] = sum;
        if (sum > max_logit) {
            max_logit = sum;
        }
    }

    // computing softmax probabilities across the four movement directions
    double exp_sum = 0.0;
    for (int c = 0; c < AI_NUM_CLASSES; ++c) {
        logits[c] = exp(logits[c] - max_logit);
        exp_sum += logits[c];
    }

    int best_dir = 0;
    double best_prob = -1.0;
    for (int c = 0; c < AI_NUM_CLASSES; ++c) {
        double p = (exp_sum > 0.0) ? (logits[c] / exp_sum) : 0.25;
        state->ai_info.class_probs[c] = p;
        if (p > best_prob) {
            best_prob = p;
            best_dir = c;
        }
    }

    state->ai_info.predicted_dir = (Direction)best_dir;

    int dx = 0, dy = 0;
    if (best_dir == DIR_UP) dy = -1;
    else if (best_dir == DIR_RIGHT) dx = 1;
    else if (best_dir == DIR_DOWN) dy = 1;
    else if (best_dir == DIR_LEFT) dx = -1;

    int px = state->pac_x + dx;
    int py = state->pac_y + dy;
    if (!game_state_is_walkable(state, px, py)) {
        px = state->pac_x;
        py = state->pac_y;
    }

    state->ai_info.predicted_x = px;
    state->ai_info.predicted_y = py;

    double t1 = now_us();
    state->ai_info.inference_time_us = t1 - t0;

    // evaluating prediction accuracy against actual movement direction
    if (state->pac_dir != DIR_NONE) {
        state->ai_info.total_predictions++;
        state->ai_info.prediction_correct = (state->ai_info.predicted_dir == state->pac_dir);
        if (state->ai_info.prediction_correct) {
            state->ai_info.correct_predictions++;
        }
    }
}

void schedule_ai(GameState *state, ScheduleFrameResult *result) {
    if (!state || !result || result->num_jobs <= 0) {
        return;
    }

    ai_predict_pacman_move(state);

    int pred_x = state->ai_info.predicted_x;
    int pred_y = state->ai_info.predicted_y;
    int n = result->num_jobs;
    int order[MAX_GHOSTS];

    // scoring each ghost by distance to the predicted future pacman coordinate
    for (int i = 0; i < n; ++i) {
        int gid = result->jobs[i].ghost_id;
        int gx = state->ghosts[gid].x;
        int gy = state->ghosts[gid].y;
        result->jobs[i].predicted_distance = abs(gx - pred_x) + abs(gy - pred_y);
        order[i] = i;
    }

    // sorting ghost jobs by shortest predicted intercept distance
    for (int i = 0; i < n - 1; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int da = result->jobs[order[i]].predicted_distance;
            int db = result->jobs[order[j]].predicted_distance;
            if (db < da) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    scheduler_finalize_order(result, order);
}
