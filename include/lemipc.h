#pragma once

#include <signal.h>
#include <stdio.h>

enum { MIN_ARGC = 2, MAX_ARGC = 3, TEAM_ARG = 1, LEVEL_ARG = 2 };
enum { NO_NUMBER = -1, NO_TEAM = 0, TEAM_MIN = 1, NUMBER_MAX_DIGITS = 9 };
enum { STOP_SIGNAL_COUNT = 4 };
enum { MS_PER_S = 1000, NS_PER_MS = 1000000 };

typedef enum e_status { STATUS_OK, STATUS_FAILED } t_status;

typedef enum e_level { LEVEL_WANDERER, LEVEL_HUNTER, LEVEL_SQUAD, LEVEL_COUNT } t_level;

typedef enum e_stop_reason { STOP_NONE, STOP_SIGNAL, STOP_OUTPUT, STOP_ERROR } t_stop_reason;

extern volatile sig_atomic_t g_stop_reason;
extern const int g_stop_signals[STOP_SIGNAL_COUNT];
extern char g_stdout_buffer[BUFSIZ];
extern char g_stderr_buffer[BUFSIZ];

t_status install_signals(void);
t_status buffer_output(void);
