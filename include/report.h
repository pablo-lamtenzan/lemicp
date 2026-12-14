#pragma once

#include "board.h"
#include "ipc.h"
#include "lemipc.h"
#include "mailbox.h"

enum { CELL_WIDTH = 3, EVENT_COUNT = 12, FAILURE_COUNT = 11, STOP_REASON_COUNT = 4 };
enum { TEAM_COLOR_COUNT = 6, NO_WINNER = 0 };

typedef enum e_event {
    EVENT_CREATED,
    EVENT_JOINED,
    EVENT_TARGET_SENT,
    EVENT_TARGET_RECEIVED,
    EVENT_MOVE,
    EVENT_DEATH,
    EVENT_VICTORY,
    EVENT_STOP_REQUESTED,
    EVENT_LEFT,
    EVENT_REMOVED,
    EVENT_SUMMARY,
    EVENT_ERROR
} t_event;

typedef enum e_failure {
    FAILURE_NONE,
    FAILURE_OPEN,
    FAILURE_JOIN,
    FAILURE_LOCK,
    FAILURE_UNLOCK,
    FAILURE_MAILBOX,
    FAILURE_SLEEP,
    FAILURE_LEAVE,
    FAILURE_SIGNALS,
    FAILURE_CLOCK,
    FAILURE_WATCH
} t_failure;

extern const char *const g_event_names[EVENT_COUNT];
extern const char *const g_stop_names[STOP_REASON_COUNT];
extern const char *const g_failure_names[FAILURE_COUNT];
extern const char g_program_name[];
extern const char g_empty_symbol[];
extern const char g_display_name[];
extern const char *const g_team_colors[TEAM_COLOR_COUNT];
extern const char g_color_reset[];
extern const char g_clear_screen[];

typedef struct s_summary {
    int winner;
    int deaths;
    int joined;
    int winner_kills;
    long duration;
} t_summary;

void report_usage(void);
void report_display_usage(void);
void report_summary(int team, const t_summary *summary);
void report_game(t_event event, int team, const t_game *game);
void report_position(t_event event, int team, t_position at);
void report_target(int team, const t_target *target);
void report_joined(int team, t_position at, int level);
void report_death(int team, t_position at, int killer);
void report_move(int team, t_position from, t_position to);
void report_winner(int team, int winner);
void report_stop(int team, t_stop_reason reason);
void report_left(int team);
void report_error(int team, t_failure failure, int error);
void print_board(const t_board *board, bool colored);
void print_frame(const t_shared *shared, long elapsed, bool terminal);
void print_game_over(void);
