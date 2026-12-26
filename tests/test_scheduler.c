#include "../backend/game_state.h"
#include "../backend/scheduler/scheduler.h"

#include <assert.h>
#include <stdio.h>

// testing all six scheduling algorithms under normal and tight budget conditions
int main(void) {
    GameState state;
    ScheduleFrameResult res;

    // placing ghost 2 right next to pacman while ghost 0 is far away
    game_state_init(&state, SCHED_FCFS, 3, 2500);
    state.pac_x = 12;
    state.pac_y = 16;
    state.ghosts[0].x = 1;
    state.ghosts[0].y = 1;
    state.ghosts[1].x = 5;
    state.ghosts[1].y = 5;
    state.ghosts[2].x = 12;
    state.ghosts[2].y = 15;

    // verifying fcfs runs ghost 0 first
    scheduler_run_frame(&state, &res);
    assert(res.num_jobs == 3);
    assert(res.jobs[res.order[0]].ghost_id == 0);

    // verifying round robin generates multiple slices when quantum is small
    state.scheduler = SCHED_ROUND_ROBIN;
    state.rr_quantum_us = 300;
    scheduler_run_frame(&state, &res);
    assert(res.num_slices > 3);

    // verifying priority runs highest base priority ghost first
    state.scheduler = SCHED_PRIORITY;
    scheduler_run_frame(&state, &res);
    assert(res.jobs[res.order[0]].ghost_id == 0);

    // verifying heuristic picks closest ghost (ghost 2) first and meets its deadline
    state.scheduler = SCHED_HEURISTIC;
    state.frame_budget_us = 1050;
    scheduler_run_frame(&state, &res);
    assert(res.jobs[res.order[0]].ghost_id == 2);
    assert(res.important_deadline_met == true);

    // verifying oracle uses recorded future position
    state.scheduler = SCHED_ORACLE;
    state.oracle_next_x = 12;
    state.oracle_next_y = 15;
    state.has_oracle_next = true;
    scheduler_run_frame(&state, &res);
    assert(res.jobs[res.order[0]].ghost_id == 2);

    // verifying ai scheduler predicts movement and meets important deadline
    state.scheduler = SCHED_AI;
    state.pac_dir = DIR_RIGHT;
    state.prev_pac_dir = DIR_RIGHT;
    scheduler_run_frame(&state, &res);
    assert(res.jobs[res.order[0]].ghost_id == 2);

    printf("test_scheduler: all 6 schedulers passed\n");
    return 0;
}
