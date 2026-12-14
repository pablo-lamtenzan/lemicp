#include "ipc.h"
#include "libft.h"
#include <errno.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>

const struct timespec g_join_poll = {.tv_sec = JOIN_POLL_MS / MS_PER_S,
                                     .tv_nsec = JOIN_POLL_MS % MS_PER_S * NS_PER_MS};

static t_status change_semaphore(const t_game *game, short delta) {
    struct sembuf operation = {.sem_num = SEM_INDEX, .sem_op = delta, .sem_flg = SEM_UNDO};

    if (semop(game->semid, &operation, OPERATION_COUNT) == -1)
        return (STATUS_FAILED);
    return (STATUS_OK);
}

/* A signal interrupts a waiting semop with EINTR: retry, the turn will see g_stop_reason. */
t_status lock(const t_game *game) {
    while (change_semaphore(game, LOCK_DELTA) == STATUS_FAILED)
        if (errno != EINTR)
            return (STATUS_FAILED);
    return (STATUS_OK);
}

t_status unlock(const t_game *game) { return (change_semaphore(game, UNLOCK_DELTA)); }

static t_status attach(t_game *game, int flags) {
    void *address = shmat(game->shmid, NULL, flags);

    if (address == (void *)-1)
        return (STATUS_FAILED);
    game->shared = address;
    return (STATUS_OK);
}

t_status detach_game(t_game *game) {
    if (game->shared == NULL)
        return (STATUS_OK);
    if (shmdt(game->shared) == -1)
        return (STATUS_FAILED);
    game->shared = NULL;
    return (STATUS_OK);
}

t_status close_game(t_game *game) {
    t_status status = STATUS_OK;

    if (detach_game(game) == STATUS_FAILED)
        status = STATUS_FAILED;
    if (unlock(game) == STATUS_FAILED)
        status = STATUS_FAILED;
    return (status);
}

t_status remove_game(t_game *game) {
    t_status status = STATUS_OK;

    if (game->msgid != NO_ID && msgctl(game->msgid, IPC_RMID, NULL) == -1)
        status = STATUS_FAILED;
    if (game->shmid != NO_ID && shmctl(game->shmid, IPC_RMID, NULL) == -1)
        status = STATUS_FAILED;
    if (detach_game(game) == STATUS_FAILED)
        status = STATUS_FAILED;
    if (semctl(game->semid, SEM_INDEX, IPC_RMID) == -1)
        status = STATUS_FAILED;
    return (status);
}

static t_status undo(t_cleanup cleanup, t_game *game) {
    int error = errno;

    cleanup(game);
    errno = error;
    return (STATUS_FAILED);
}

static t_status create_game(t_game *game) {
    t_semun argument = {.val = SEM_FREE};

    game->created = true;
    game->shmid = shmget(GAME_KEY, sizeof(t_shared), IPC_CREAT | IPC_EXCL | IPC_MODE);
    if (game->shmid == -1)
        return (STATUS_FAILED);
    game->msgid = msgget(GAME_KEY, IPC_CREAT | IPC_EXCL | IPC_MODE);
    if (game->msgid == -1 || attach(game, ATTACH_WRITE) == STATUS_FAILED)
        return (STATUS_FAILED);
    ft_bzero(game->shared, sizeof(t_shared));
    game->shared->started = time(NULL);
    if (game->shared->started == (time_t)-1)
        return (STATUS_FAILED);
    if (semctl(game->semid, SEM_INDEX, SETVAL, argument) == -1)
        return (STATUS_FAILED);
    return (lock(game));
}

static t_status wait_until_published(const t_game *game) {
    struct semid_ds semaphore;
    t_semun argument = {.buf = &semaphore};
    int tries = 0;

    while (tries < JOIN_RETRIES && g_stop_reason == STOP_NONE) {
        if (semctl(game->semid, SEM_INDEX, IPC_STAT, argument) == -1)
            return (STATUS_FAILED);
        if (semaphore.sem_otime != NEVER_USED)
            return (STATUS_OK);
        if (nanosleep(&g_join_poll, NULL) == -1 && errno != EINTR)
            return (STATUS_FAILED);
        tries++;
    }
    errno = g_stop_reason == STOP_NONE ? ETIMEDOUT : EINTR;
    return (STATUS_FAILED);
}

static t_status join_game(t_game *game) {
    game->semid = semget(GAME_KEY, SEM_COUNT, IPC_MODE);
    if (game->semid == -1 || wait_until_published(game) == STATUS_FAILED ||
        lock(game) == STATUS_FAILED)
        return (STATUS_FAILED);
    game->shmid = shmget(GAME_KEY, sizeof(t_shared), IPC_MODE);
    if (game->shmid != -1)
        game->msgid = msgget(GAME_KEY, IPC_MODE);
    if (game->shmid == -1 || game->msgid == -1 || attach(game, ATTACH_WRITE) == STATUS_FAILED)
        return (undo(close_game, game));
    return (STATUS_OK);
}

static void forget(t_game *game) {
    *game = (t_game){.semid = NO_ID, .shmid = NO_ID, .msgid = NO_ID, .shared = NULL};
}

t_status open_game(t_game *game) {
    forget(game);
    game->semid = semget(GAME_KEY, SEM_COUNT, IPC_CREAT | IPC_EXCL | IPC_MODE);
    if (game->semid != -1) {
        if (create_game(game) == STATUS_FAILED)
            return (undo(remove_game, game));
        return (STATUS_OK);
    }
    if (errno != EEXIST)
        return (STATUS_FAILED);
    return (join_game(game));
}

t_status watch_game(t_game *game) {
    forget(game);
    game->semid = semget(GAME_KEY, SEM_COUNT, IPC_MODE);
    if (game->semid == -1 || wait_until_published(game) == STATUS_FAILED)
        return (STATUS_FAILED);
    game->shmid = shmget(GAME_KEY, sizeof(t_shared), IPC_MODE);
    if (game->shmid == -1 || attach(game, SHM_RDONLY) == STATUS_FAILED)
        return (STATUS_FAILED);
    return (STATUS_OK);
}
