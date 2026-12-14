#include "unit.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>

const char g_green[] = "\033[32m";
const char g_reset[] = "\033[0m";

static t_position at(int x, int y) { return ((t_position){.x = x, .y = y}); }

static t_board board_with(const t_position *positions, const int *teams, int count) {
    t_board board = {0};

    for (int i = 0; i < count; i++)
        set_tile(&board, positions[i], teams[i]);
    return (board);
}

static void dies_when_two_of_one_enemy_team_touch(void) {
    const int teams[] = {ME, ENEMY, ENEMY};
    const t_position orthogonal[] = {at(5, 5), at(4, 5), at(6, 5)};
    const t_position diagonal[] = {at(5, 5), at(4, 4), at(6, 6)};
    const t_position mixed[] = {at(5, 5), at(5, 4), at(6, 6)};
    const t_position corner[] = {at(0, 0), at(1, 0), at(1, 1)};
    t_board board;

    board = board_with(orthogonal, teams, 3);
    assert(find_killer(&board, at(5, 5), ME) == ENEMY);
    board = board_with(diagonal, teams, 3);
    assert(find_killer(&board, at(5, 5), ME) == ENEMY);
    board = board_with(mixed, teams, 3);
    assert(find_killer(&board, at(5, 5), ME) == ENEMY);
    board = board_with(corner, teams, 3);
    assert(find_killer(&board, at(0, 0), ME) == ENEMY);
}

static void survives_mixed_enemies_teammates_and_lone_enemies(void) {
    const t_position around[] = {at(5, 5), at(4, 5), at(6, 5)};
    const int two_teams[] = {ME, ENEMY, OTHER_ENEMY};
    const int teammates[] = {ME, ME, ME};
    const t_position edge[] = {at(0, 5), at(1, 5)};
    const int one_enemy[] = {ME, ENEMY};
    t_board board;

    board = board_with(around, two_teams, 3);
    assert(find_killer(&board, at(5, 5), ME) == EMPTY);
    board = board_with(around, teammates, 3);
    assert(find_killer(&board, at(5, 5), ME) == EMPTY);
    board = board_with(edge, one_enemy, 2);
    assert(find_killer(&board, at(0, 5), ME) == EMPTY);
}

static void counts_teams_left(void) {
    const t_position positions[] = {at(0, 0), at(3, 3)};
    const int same_team[] = {ENEMY, ENEMY};
    const int two_teams[] = {ME, ENEMY};
    t_board board = {0};

    assert(sole_team(&board) == EMPTY);
    board = board_with(positions, same_team, 2);
    assert(sole_team(&board) == ENEMY);
    board = board_with(positions, two_teams, 2);
    assert(sole_team(&board) == MIXED);
}

static void targets_received_enemy_or_nearest_in_reading_order(void) {
    const t_position positions[] = {at(5, 5), at(5, 3), at(3, 5), at(9, 9)};
    const int teams[] = {ME, ENEMY, ENEMY, ENEMY};
    t_board board = board_with(positions, teams, 4);
    t_position received = at(9, 9);
    t_position teammate = at(5, 5);
    t_position target;

    assert(choose_target(&board, ME, at(5, 5), &received, &target) && is_same(target, at(9, 9)));
    assert(choose_target(&board, ME, at(5, 5), &teammate, &target) && is_same(target, at(5, 3)));
    assert(choose_target(&board, ME, at(5, 5), NULL, &target) && is_same(target, at(5, 3)));
}

static void steps_towards_the_attack_ring(void) {
    const t_position game[] = {at(0, 0), at(1, 0), at(2, 0)};
    const int teams[] = {ME, ENEMY, ENEMY};
    t_board board = board_with(game, teams, 3);

    assert(is_same(choose_step(&board, at(2, 0), at(0, 0)), at(2, 1)));
    assert(is_same(choose_step(&board, at(1, 0), at(0, 0)), at(1, 0)));
    set_tile(&board, at(2, 0), EMPTY);
    set_tile(&board, at(2, 1), ENEMY);
    assert(is_same(choose_step(&board, at(2, 1), at(0, 0)), at(1, 1)));
}

static void takes_the_next_free_direction_or_stays(void) {
    const t_position blocked_up[] = {at(0, 0), at(3, 2), at(3, 1)};
    const int teams[] = {ME, ENEMY, ME};
    t_board board = board_with(blocked_up, teams, 3);

    assert(is_same(choose_step(&board, at(3, 2), at(0, 0)), at(2, 2)));
    set_tile(&board, at(2, 2), ME);
    assert(is_same(choose_step(&board, at(3, 2), at(0, 0)), at(3, 2)));
}

static void places_new_players_far_from_everyone(void) {
    t_board board = {0};
    t_position found;

    assert(find_farthest_empty(&board, &found) && is_same(found, at(0, 0)));
    set_tile(&board, found, ME);
    assert(find_farthest_empty(&board, &found) &&
           is_same(found, at(BOARD_WIDTH - 1, BOARD_HEIGHT - 1)));
    set_tile(&board, found, ENEMY);
    assert(find_farthest_empty(&board, &found) && is_same(found, at(BOARD_WIDTH - 1, 0)));
    for (int index = 0; index < TILE_COUNT; index++)
        set_tile(&board, position_at(index), ME);
    assert(!find_farthest_empty(&board, &found));
}

static void credits_kills_per_team(void) {
    t_score score = {0};

    credit_kill(&score, ENEMY);
    credit_kill(&score, OTHER_ENEMY);
    credit_kill(&score, ENEMY);
    assert(kills_of(&score, ENEMY) == 2);
    assert(kills_of(&score, OTHER_ENEMY) == 1);
    assert(kills_of(&score, ME) == 0);
}

static void wanders_and_turns_when_blocked(void) {
    t_board board = {0};
    t_direction heading = DIRECTION_UP;

    assert(is_same(wander(&board, at(0, 0), &heading), at(1, 0)) && heading == 1);
    assert(is_same(wander(&board, at(1, 0), &heading), at(2, 0)) && heading == 1);
    set_tile(&board, at(1, 0), ENEMY);
    set_tile(&board, at(0, 1), ENEMY);
    assert(is_same(wander(&board, at(0, 0), &heading), at(0, 0)));
}

int main(void) {
    wanders_and_turns_when_blocked();
    credits_kills_per_team();
    places_new_players_far_from_everyone();
    dies_when_two_of_one_enemy_team_touch();
    survives_mixed_enemies_teammates_and_lone_enemies();
    counts_teams_left();
    targets_received_enemy_or_nearest_in_reading_order();
    steps_towards_the_attack_ring();
    takes_the_next_free_direction_or_stays();
    if (isatty(STDOUT_FILENO))
        printf("%sPASS%s unit\n", g_green, g_reset);
    else
        printf("PASS unit\n");
    return (0);
}
