#pragma once

#include "board.h"
#include "ipc.h"
#include "mailbox.h"
#include "report.h"
#include "strategy.h"
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

enum { TICK_MS = 250 };

typedef struct s_behavior {
    bool talks;
    bool chases;
} t_behavior;

typedef enum e_ending { ENDING_NONE, ENDING_STOP, ENDING_DEATH } t_ending;

typedef struct s_player {
    int team;
    t_position position;
    t_game game;
    t_level level;
    t_direction heading;
    int killer;
    t_failure failure;
    int error;
} t_player;

typedef struct s_turn {
    t_position from;
    bool received;
    t_target target;
    bool has_enemy;
    t_position enemy;
    bool sent;
    t_board snapshot;
} t_turn;

extern const struct timespec g_tick;
extern const t_behavior g_behaviors[LEVEL_COUNT];

int play(int team, t_level level);
