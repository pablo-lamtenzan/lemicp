#pragma once

#include "board.h"
#include "lemipc.h"
#include "score.h"
#include <stdbool.h>
#include <sys/sem.h>
#include <time.h>

enum { GAME_KEY = 0x4c454d49, IPC_MODE = 0600, NO_ID = -1 };
enum { SEM_COUNT = 1, SEM_INDEX = 0, SEM_FREE = 1, OPERATION_COUNT = 1 };
enum { LOCK_DELTA = -1, UNLOCK_DELTA = 1, NEVER_USED = 0 };
enum { JOIN_POLL_MS = 10, JOIN_RETRIES = 500, ATTACH_WRITE = 0 };

typedef struct s_shared {
    t_board board;
    bool stopping;
    time_t started;
    int joined;
    int deaths;
    int winner;
    t_score score;
} t_shared;

typedef struct s_game {
    int semid;
    int shmid;
    int msgid;
    bool created;
    t_shared *shared;
} t_game;

typedef union u_semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
} t_semun;

typedef t_status (*t_cleanup)(t_game *game);

extern const struct timespec g_join_poll;

t_status open_game(t_game *game);
t_status watch_game(t_game *game);
t_status lock(const t_game *game);
t_status unlock(const t_game *game);
t_status detach_game(t_game *game);
t_status close_game(t_game *game);
t_status remove_game(t_game *game);
