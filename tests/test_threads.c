#include "../backend/game_state.h"
#include "../backend/powerups/extra_ghost.h"
#include "../backend/powerups/powerups.h"
#include "../backend/scheduler/scheduler.h"
#include "../backend/threads/thread_manager.h"

#include <assert.h>
#include <stdio.h>

// testing posix thread creation, synchronized dispatch, and temporary ghost expiration
int main(void) {
    GameState state;
    ThreadManager tm;

    game_state_init(&state, SCHED_HEURISTIC, 3, 4000);
    assert(thread_manager_init(&tm, &state) == true);

    ScheduleFrameResult res;
    scheduler_run_frame(&state, &res);
    thread_manager_dispatch_frame(&tm, &res);

    // testing red ball temporary ghost spawn and 10-second expiration cleanup
    assert(powerups_collect_red(&state, &tm) == true);
    assert(state.num_ghosts == 4);

    // verifying concurrency cap prevents exceeding MAX_GHOSTS
    for (int i = 0; i < 10; ++i) {
        extra_ghost_spawn(&state, &tm, 10.0);
    }
    assert(state.num_ghosts <= MAX_GHOSTS);

    // advancing timer past 10 seconds to verify safe worker thread cleanup
    powerups_update(&state, &tm, 11.0);
    assert(state.num_ghosts == 3);

    thread_manager_shutdown(&tm);
    printf("test_threads: worker threads, synchronization, and extra ghost cleanup passed\n");
    return 0;
}
