#include "strategy.h"
#include <stddef.h>

const t_position g_directions[DIRECTION_COUNT] = {
    [DIRECTION_UP] = {0, -1},
    [DIRECTION_RIGHT] = {1, 0},
    [DIRECTION_DOWN] = {0, 1},
    [DIRECTION_LEFT] = {-1, 0},
};

static bool is_touching(t_position a, t_position b) {
    for (int i = 0; i < NEIGHBOUR_COUNT; i++)
        if (is_same(add(b, g_neighbours[i]), a))
            return (true);
    return (false);
}

static bool is_enemy(const t_board *board, int team, t_position at) {
    int other = tile_at(board, at);

    return (other != EMPTY && other != team);
}

static bool find_nearest_enemy(const t_board *board, int team, t_position me, t_position *nearest) {
    bool found = false;

    for (int index = 0; index < TILE_COUNT; index++) {
        t_position at = position_at(index);

        if (is_enemy(board, team, at) && (!found || distance(me, at) < distance(me, *nearest))) {
            *nearest = at;
            found = true;
        }
    }
    return (found);
}

static bool find_nearest_free_around(const t_board *board, t_position me, t_position target,
                                     t_position *nearest) {
    bool found = false;

    for (int i = 0; i < NEIGHBOUR_COUNT; i++) {
        t_position at = add(target, g_neighbours[i]);

        if (is_free(board, at) && (!found || distance(me, at) < distance(me, *nearest))) {
            *nearest = at;
            found = true;
        }
    }
    return (found);
}

bool choose_target(const t_board *board, int team, t_position me, const t_position *received,
                   t_position *target) {
    if (received != NULL && is_enemy(board, team, *received)) {
        *target = *received;
        return (true);
    }
    return (find_nearest_enemy(board, team, me, target));
}

t_position choose_step(const t_board *board, t_position me, t_position target) {
    t_position goal;

    if (is_touching(me, target) || !find_nearest_free_around(board, me, target, &goal))
        return (me);
    for (int i = 0; i < DIRECTION_COUNT; i++) {
        t_position next = add(me, g_directions[i]);

        if (is_free(board, next) && distance(next, goal) < distance(me, goal))
            return (next);
    }
    return (me);
}

t_position wander(const t_board *board, t_position me, t_direction *heading) {
    for (int turn = 0; turn < DIRECTION_COUNT; turn++) {
        t_position next = add(me, g_directions[*heading]);

        if (is_free(board, next))
            return (next);
        *heading = (*heading + 1) % DIRECTION_COUNT;
    }
    return (me);
}
