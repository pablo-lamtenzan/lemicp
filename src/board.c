#include "board.h"
#include <stdlib.h>

const t_position g_neighbours[NEIGHBOUR_COUNT] = {
    {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
};

t_position position_at(int index) {
    return ((t_position){.x = index % BOARD_WIDTH, .y = index / BOARD_WIDTH});
}

t_position add(t_position a, t_position b) {
    return ((t_position){.x = a.x + b.x, .y = a.y + b.y});
}

bool is_same(t_position a, t_position b) { return (a.x == b.x && a.y == b.y); }

int distance(t_position a, t_position b) { return (abs(a.x - b.x) + abs(a.y - b.y)); }

bool is_inside(t_position at) {
    return (at.x >= 0 && at.x < BOARD_WIDTH && at.y >= 0 && at.y < BOARD_HEIGHT);
}

int tile_at(const t_board *board, t_position at) {
    if (!is_inside(at))
        return (EMPTY);
    return (board->tiles[at.y][at.x]);
}

void set_tile(t_board *board, t_position at, int team) { board->tiles[at.y][at.x] = team; }

bool is_free(const t_board *board, t_position at) {
    return (is_inside(at) && tile_at(board, at) == EMPTY);
}

static int distance_to_nearest_player(const t_board *board, t_position from) {
    int nearest = TILE_COUNT;

    for (int index = 0; index < TILE_COUNT; index++) {
        t_position at = position_at(index);

        if (!is_free(board, at) && distance(from, at) < nearest)
            nearest = distance(from, at);
    }
    return (nearest);
}

bool find_farthest_empty(const t_board *board, t_position *found) {
    int farthest = 0;

    for (int index = 0; index < TILE_COUNT; index++) {
        t_position at = position_at(index);
        int candidate = distance_to_nearest_player(board, at);

        if (candidate > farthest) {
            *found = at;
            farthest = candidate;
        }
    }
    return (farthest > 0);
}

static int count_around(const t_board *board, t_position at, int team) {
    int count = 0;

    for (int i = 0; i < NEIGHBOUR_COUNT; i++)
        if (tile_at(board, add(at, g_neighbours[i])) == team)
            count++;
    return (count);
}

int find_killer(const t_board *board, t_position at, int team) {
    for (int i = 0; i < NEIGHBOUR_COUNT; i++) {
        int other = tile_at(board, add(at, g_neighbours[i]));

        if (other != EMPTY && other != team && count_around(board, at, other) >= KILLERS_NEEDED)
            return (other);
    }
    return (EMPTY);
}

int count_team(const t_board *board, int team) {
    int count = 0;

    for (int index = 0; index < TILE_COUNT; index++)
        if (tile_at(board, position_at(index)) == team)
            count++;
    return (count);
}

bool is_first_of_team(const t_board *board, int index) {
    int team = tile_at(board, position_at(index));

    for (int before = 0; before < index; before++)
        if (tile_at(board, position_at(before)) == team)
            return (false);
    return (true);
}

int sole_team(const t_board *board) {
    int found = EMPTY;

    for (int index = 0; index < TILE_COUNT; index++) {
        int team = tile_at(board, position_at(index));

        if (team == EMPTY)
            continue;
        if (found == EMPTY)
            found = team;
        else if (team != found)
            return (MIXED);
    }
    return (found);
}
