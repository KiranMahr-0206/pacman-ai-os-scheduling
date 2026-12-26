#ifndef MODEL_WEIGHTS_H
#define MODEL_WEIGHTS_H

// defining logistic regression feature count and movement classes
#define AI_NUM_FEATURES 8
#define AI_NUM_CLASSES 4

// storing multinomial logistic regression weights trained on pacman gameplay features
// features: [pac_x_norm, pac_y_norm, prev_dx, prev_dy, open_up, open_right, open_down, open_left]
// classes: 0 = UP, 1 = RIGHT, 2 = DOWN, 3 = LEFT
static const double AI_MODEL_WEIGHTS[AI_NUM_CLASSES][AI_NUM_FEATURES] = {
    // class 0 (up): prefers open up corridor and upward momentum
    { 0.12, -0.35, -0.08, -2.45,  3.15, -0.55, -1.10, -0.55},
    // class 1 (right): prefers open right corridor and rightward momentum
    {-0.32,  0.09,  2.50,  0.05, -0.58,  3.18, -0.52, -1.15},
    // class 2 (down): prefers open down corridor and downward momentum
    { 0.10,  0.34,  0.06,  2.48, -1.12, -0.54,  3.14, -0.56},
    // class 3 (left): prefers open left corridor and leftward momentum
    { 0.30, -0.08, -2.48, -0.04, -0.56, -1.14, -0.52,  3.16}
};

// storing class bias terms for logistic regression logits
static const double AI_MODEL_BIAS[AI_NUM_CLASSES] = {
    -0.18, -0.14, -0.16, -0.15
};

#endif
