#include "recorder.h"

#include <stdio.h>
#include <string.h>

void recorder_init(WorkloadRecorder *rec) {
    if (!rec) {
        return;
    }
    memset(rec, 0, sizeof(WorkloadRecorder));
}

void recorder_start(WorkloadRecorder *rec) {
    if (!rec) {
        return;
    }
    rec->count = 0;
    rec->recording = true;
}

bool recorder_capture_frame(WorkloadRecorder *rec, const GameState *state, bool bonus_event, bool red_event) {
    if (!rec || !state || !rec->recording || rec->count >= MAX_REPLAY_FRAMES) {
        return false;
    }

    RecordedFrame *f = &rec->frames[rec->count++];
    memset(f, 0, sizeof(RecordedFrame));
    f->frame = state->frame;
    f->pac_x = state->pac_x;
    f->pac_y = state->pac_y;
    f->pac_dir = state->pac_dir;
    f->prev_pac_dir = state->prev_pac_dir;
    f->num_ghosts = state->num_ghosts;
    f->frame_budget_us = state->frame_budget_us;
    f->bonus_event = bonus_event;
    f->red_event = red_event;

    for (int i = 0; i < MAX_GHOSTS; ++i) {
        f->ghost_x[i] = state->ghosts[i].x;
        f->ghost_y[i] = state->ghosts[i].y;
        f->ghost_work_units[i] = state->ghosts[i].work_units;
        f->ghost_temp[i] = state->ghosts[i].is_temporary;
    }
    return true;
}

bool recorder_save_csv(const WorkloadRecorder *rec, const char *filepath) {
    if (!rec || !filepath) {
        return false;
    }
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        return false;
    }

    fprintf(fp, "frame,pac_x,pac_y,pac_dir,prev_pac_dir,num_ghosts,budget_us,bonus_event,red_event");
    for (int i = 0; i < MAX_GHOSTS; ++i) {
        fprintf(fp, ",g%d_x,g%d_y,g%d_work,g%d_temp", i, i, i, i);
    }
    fprintf(fp, "\n");

    for (int k = 0; k < rec->count; ++k) {
        const RecordedFrame *f = &rec->frames[k];
        fprintf(fp, "%d,%d,%d,%d,%d,%d,%d,%d,%d",
                f->frame, f->pac_x, f->pac_y, (int)f->pac_dir, (int)f->prev_pac_dir,
                f->num_ghosts, f->frame_budget_us, f->bonus_event ? 1 : 0, f->red_event ? 1 : 0);
        for (int i = 0; i < MAX_GHOSTS; ++i) {
            fprintf(fp, ",%d,%d,%d,%d",
                    f->ghost_x[i], f->ghost_y[i], f->ghost_work_units[i], f->ghost_temp[i] ? 1 : 0);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return true;
}

bool recorder_load_csv(WorkloadRecorder *rec, const char *filepath) {
    if (!rec || !filepath) {
        return false;
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        return false;
    }

    recorder_init(rec);
    char line[1024];

    // skipping csv header line
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return false;
    }

    while (rec->count < MAX_REPLAY_FRAMES && fgets(line, sizeof(line), fp) != NULL) {
        RecordedFrame *f = &rec->frames[rec->count];
        int pac_dir = 0, prev_dir = 0, bonus = 0, red = 0;
        int offset = 0;
        if (sscanf(line, "%d,%d,%d,%d,%d,%d,%d,%d,%d%n",
                   &f->frame, &f->pac_x, &f->pac_y, &pac_dir, &prev_dir,
                   &f->num_ghosts, &f->frame_budget_us, &bonus, &red, &offset) != 9) {
            continue;
        }
        f->pac_dir = (Direction)pac_dir;
        f->prev_pac_dir = (Direction)prev_dir;
        f->bonus_event = (bonus != 0);
        f->red_event = (red != 0);

        const char *ptr = line + offset;
        for (int i = 0; i < MAX_GHOSTS; ++i) {
            int temp = 0, read_chars = 0;
            if (sscanf(ptr, ",%d,%d,%d,%d%n",
                       &f->ghost_x[i], &f->ghost_y[i], &f->ghost_work_units[i], &temp, &read_chars) == 4) {
                f->ghost_temp[i] = (temp != 0);
                ptr += read_chars;
            }
        }
        rec->count++;
    }

    fclose(fp);
    return rec->count > 0;
}
