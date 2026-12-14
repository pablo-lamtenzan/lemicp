#pragma once

#include "board.h"

typedef enum e_direction {
    DIRECTION_UP,
    DIRECTION_RIGHT,
    DIRECTION_DOWN,
    DIRECTION_LEFT,
    DIRECTION_COUNT
} t_direction;

extern const t_position g_directions[DIRECTION_COUNT];

bool choose_target(const t_board *board, int team, t_position me, const t_position *received,
                   t_position *target);
t_position wander(const t_board *board, t_position me, t_direction *heading);
t_position choose_step(const t_board *board, t_position me, t_position target);
