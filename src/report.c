#include "report.h"
#include <string.h>
#include <unistd.h>

const char *const g_event_names[EVENT_COUNT] = {
    [EVENT_CREATED] = "created",
    [EVENT_JOINED] = "joined",
    [EVENT_TARGET_SENT] = "target_sent",
    [EVENT_TARGET_RECEIVED] = "target_received",
    [EVENT_MOVE] = "move",
    [EVENT_DEATH] = "death",
    [EVENT_VICTORY] = "victory",
    [EVENT_STOP_REQUESTED] = "stop_requested",
    [EVENT_LEFT] = "left",
    [EVENT_REMOVED] = "removed",
    [EVENT_SUMMARY] = "summary",
    [EVENT_ERROR] = "error",
};

const char *const g_stop_names[STOP_REASON_COUNT] = {
    [STOP_NONE] = "none",
    [STOP_SIGNAL] = "signal",
    [STOP_OUTPUT] = "output",
    [STOP_ERROR] = "error",
};

const char *const g_failure_names[FAILURE_COUNT] = {
    [FAILURE_NONE] = "none",   [FAILURE_OPEN] = "open_game", [FAILURE_JOIN] = "join_refused",
    [FAILURE_LOCK] = "lock",   [FAILURE_UNLOCK] = "unlock",  [FAILURE_MAILBOX] = "mailbox",
    [FAILURE_SLEEP] = "sleep", [FAILURE_LEAVE] = "leave",    [FAILURE_SIGNALS] = "signals",
    [FAILURE_CLOCK] = "clock", [FAILURE_WATCH] = "watch",
};

const char g_program_name[] = "lemipc";
const char g_empty_symbol[] = ".";
const char g_display_name[] = "lemipc_display";
const char *const g_team_colors[TEAM_COLOR_COUNT] = {
    "\033[31m", "\033[32m", "\033[33m", "\033[34m", "\033[35m", "\033[36m",
};
const char g_color_reset[] = "\033[0m";
const char g_clear_screen[] = "\033[H\033[2J";

static void check(bool failed) {
    if (failed && g_stop_reason == STOP_NONE)
        g_stop_reason = STOP_OUTPUT;
}

static bool print_event(t_event event, int team) {
    return (fprintf(stderr, "event=%s pid=%d team=%d", g_event_names[event], (int)getpid(), team) <
            0);
}

void report_usage(void) {
    check(fprintf(stderr, "usage: %s <team> [level 0-%d]\n", g_program_name, LEVEL_COUNT - 1) < 0);
}

void report_display_usage(void) { check(fprintf(stderr, "usage: %s\n", g_display_name) < 0); }

void report_summary(int team, const t_summary *summary) {
    check(print_event(EVENT_SUMMARY, team) ||
          fprintf(stderr, " winner=%d winner_kills=%d deaths=%d joined=%d duration_s=%ld\n",
                  summary->winner, summary->winner_kills, summary->deaths, summary->joined,
                  summary->duration) < 0);
}

void report_game(t_event event, int team, const t_game *game) {
    check(print_event(event, team) || fprintf(stderr, " semid=%d shmid=%d msgid=%d\n", game->semid,
                                              game->shmid, game->msgid) < 0);
}

void report_position(t_event event, int team, t_position at) {
    check(print_event(event, team) || fprintf(stderr, " x=%d y=%d\n", at.x, at.y) < 0);
}

void report_target(int team, const t_target *target) {
    check(print_event(EVENT_TARGET_RECEIVED, team) ||
          fprintf(stderr, " from_pid=%d x=%d y=%d\n", (int)target->from_pid, target->position.x,
                  target->position.y) < 0);
}

void report_joined(int team, t_position at, int level) {
    check(print_event(EVENT_JOINED, team) ||
          fprintf(stderr, " x=%d y=%d level=%d\n", at.x, at.y, level) < 0);
}

void report_death(int team, t_position at, int killer) {
    check(print_event(EVENT_DEATH, team) ||
          fprintf(stderr, " x=%d y=%d killer=%d\n", at.x, at.y, killer) < 0);
}

void report_move(int team, t_position from, t_position to) {
    check(print_event(EVENT_MOVE, team) || fprintf(stderr, " from_x=%d from_y=%d to_x=%d to_y=%d\n",
                                                   from.x, from.y, to.x, to.y) < 0);
}

void report_winner(int team, int winner) {
    check(print_event(EVENT_VICTORY, team) || fprintf(stderr, " winner=%d\n", winner) < 0);
}

void report_stop(int team, t_stop_reason reason) {
    check(print_event(EVENT_STOP_REQUESTED, team) ||
          fprintf(stderr, " reason=%s\n", g_stop_names[reason]) < 0);
}

void report_left(int team) { check(print_event(EVENT_LEFT, team) || fprintf(stderr, "\n") < 0); }

void report_error(int team, t_failure failure, int error) {
    check(print_event(EVENT_ERROR, team) || fprintf(stderr, " failure=%s reason=\"%s\"\n",
                                                    g_failure_names[failure], strerror(error)) < 0);
}

static bool print_team(int team, bool colored) {
    if (colored)
        return (printf("%s%*d%s", g_team_colors[team % TEAM_COLOR_COUNT], CELL_WIDTH, team,
                       g_color_reset) < 0);
    return (printf("%*d", CELL_WIDTH, team) < 0);
}

static bool write_board(const t_board *board, bool colored) {
    bool failed = false;

    for (int y = 0; y < BOARD_HEIGHT; y++) {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            int team = board->tiles[y][x];

            if (team == EMPTY)
                failed |= printf("%*s", CELL_WIDTH, g_empty_symbol) < 0;
            else
                failed |= print_team(team, colored);
        }
        failed |= printf("\n") < 0;
    }
    failed |= printf("\n") < 0;
    return (failed);
}

void print_board(const t_board *board, bool colored) {
    check(write_board(board, colored) || fflush(stdout) == EOF);
}

static bool write_legend(const t_shared *shared, bool colored) {
    const t_board *board = &shared->board;
    bool failed = false;

    for (int index = 0; index < TILE_COUNT; index++) {
        int team = tile_at(board, position_at(index));

        if (team != EMPTY && is_first_of_team(board, index)) {
            failed |= printf("team") < 0 || print_team(team, colored);
            failed |= printf(": %d alive, %d kills\n", count_team(board, team),
                             kills_of(&shared->score, team)) < 0;
        }
    }
    return (failed);
}

static bool write_banner(const t_shared *shared) {
    if (shared->winner != NO_WINNER)
        return (printf("team %d wins\n", shared->winner) < 0);
    if (shared->stopping)
        return (printf("game stopped\n") < 0);
    return (false);
}

void print_frame(const t_shared *shared, long elapsed, bool terminal) {
    bool failed = false;

    if (terminal)
        failed |= printf("%s", g_clear_screen) < 0;
    failed |= printf("%s  joined=%d deaths=%d time=%lds\n\n", g_display_name, shared->joined,
                     shared->deaths, elapsed) < 0;
    failed |= write_board(&shared->board, terminal);
    failed |= write_legend(shared, terminal);
    failed |= write_banner(shared);
    failed |= fflush(stdout) == EOF;
    check(failed);
}

void print_game_over(void) { check(printf("game over\n") < 0 || fflush(stdout) == EOF); }
