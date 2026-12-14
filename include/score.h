#pragma once

#include "board.h"

enum { TALLY_COUNT = TILE_COUNT };

typedef struct s_tally {
    int team;
    int kills;
} t_tally;

typedef struct s_score {
    t_tally tallies[TALLY_COUNT];
} t_score;

void credit_kill(t_score *score, int team);
int kills_of(const t_score *score, int team);
