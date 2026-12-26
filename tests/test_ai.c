#include "../backend/game_state.h"
#include "../backend/scheduler/scheduler.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

// testing c-based logistic regression inference probabilities and speed
int main(void) {
    GameState state;
    game_state_init(&state, SCHED_AI, 3, 3500);

    // placing pacman in a horizontal corridor moving right
    state.pac_x = 10;
    state.pac_y = 4;
    state.pac_dir = DIR_RIGHT;
    state.prev_pac_dir = DIR_RIGHT;

    ai_predict_pacman_move(&state);

    double prob_sum = 0.0;
    for (int i = 0; i < 4; ++i) {
        assert(state.ai_info.class_probs[i] >= 0.0 && state.ai_info.class_probs[i] <= 1.0);
        prob_sum += state.ai_info.class_probs[i];
    }
    assert(fabs(prob_sum - 1.0) < 1e-4);
    assert(state.ai_info.predicted_dir == DIR_RIGHT);
    assert(state.ai_info.inference_time_us >= 0.0);

    printf("test_ai: logistic regression inference passed (dir=%d, time=%.3f us)\n",
           (int)state.ai_info.predicted_dir, state.ai_info.inference_time_us);
    return 0;
}
