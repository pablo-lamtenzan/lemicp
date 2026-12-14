#pragma once

#include "board.h"
#include <sys/types.h>

typedef struct s_message {
    long team;
    int x;
    int y;
    pid_t from_pid;
} t_message;

enum { MESSAGE_SIZE = sizeof(t_message) - sizeof(long) };

typedef enum e_mail { MAIL_DONE, MAIL_NOTHING, MAIL_FAILED } t_mail;

typedef struct s_target {
    t_position position;
    pid_t from_pid;
} t_target;

t_mail receive_target(int msgid, int team, t_target *target);
t_mail send_target(int msgid, int team, t_position target);
