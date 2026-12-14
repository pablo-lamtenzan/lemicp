#include "score.h"

void credit_kill(t_score *score, int team) {
    for (int i = 0; i < TALLY_COUNT; i++) {
        if (score->tallies[i].team == team) {
            score->tallies[i].kills++;
            return;
        }
        if (score->tallies[i].team == EMPTY) {
            score->tallies[i] = (t_tally){.team = team, .kills = 1};
            return;
        }
    }
}

int kills_of(const t_score *score, int team) {
    for (int i = 0; i < TALLY_COUNT; i++)
        if (score->tallies[i].team == team)
            return (score->tallies[i].kills);
    return (0);
}
