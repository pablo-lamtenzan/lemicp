#pragma once

#include <stdbool.h>

enum {
    BOARD_MIN_SIDE = 1,
    BOARD_MAX_SIDE = 100,
    BOARD_WIDTH = BOARD_WIDTH_SETTING,
    BOARD_HEIGHT = BOARD_HEIGHT_SETTING,
    TILE_COUNT = BOARD_WIDTH * BOARD_HEIGHT
};

_Static_assert(BOARD_WIDTH >= BOARD_MIN_SIDE && BOARD_WIDTH <= BOARD_MAX_SIDE,
               "BOARD_WIDTH must be between 1 and 100");
_Static_assert(BOARD_HEIGHT >= BOARD_MIN_SIDE && BOARD_HEIGHT <= BOARD_MAX_SIDE,
               "BOARD_HEIGHT must be between 1 and 100");
enum { EMPTY = 0, MIXED = -1 };
enum { KILLERS_NEEDED = 2, NEIGHBOUR_COUNT = 8 };

typedef struct s_position {
    int x;
    int y;
} t_position;

typedef struct s_board {
    int tiles[BOARD_HEIGHT][BOARD_WIDTH];
} t_board;

extern const t_position g_neighbours[NEIGHBOUR_COUNT];

t_position position_at(int index);
t_position add(t_position a, t_position b);
bool is_same(t_position a, t_position b);
int distance(t_position a, t_position b);
bool is_inside(t_position at);
int tile_at(const t_board *board, t_position at);
void set_tile(t_board *board, t_position at, int team);
bool is_free(const t_board *board, t_position at);
bool find_farthest_empty(const t_board *board, t_position *found);
int find_killer(const t_board *board, t_position at, int team);
int sole_team(const t_board *board);
int count_team(const t_board *board, int team);
bool is_first_of_team(const t_board *board, int index);
