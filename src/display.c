#include "display.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

const struct timespec g_refresh = {.tv_sec = REFRESH_MS / MS_PER_S,
                                   .tv_nsec = REFRESH_MS % MS_PER_S * NS_PER_MS};

/* IPC_RMID by the last player: a waiting semop fails with EIDRM, a later one with EINVAL. */
static bool is_game_over(int error) { return (error == EIDRM || error == EINVAL); }

/* No game yet: semget/shmget fail with ENOENT. */
static bool is_not_ready(int error) { return (error == ENOENT || is_game_over(error)); }

static t_status wait_for_game(t_game *game) {
    while (watch_game(game) == STATUS_FAILED) {
        if (!is_not_ready(errno) || g_stop_reason != STOP_NONE)
            return (STATUS_FAILED);
        if (nanosleep(&g_refresh, NULL) == -1 && errno != EINTR)
            return (STATUS_FAILED);
    }
    return (STATUS_OK);
}

static int watch(t_game *game, bool terminal) {
    t_shared snapshot;
    time_t now;

    while (g_stop_reason == STOP_NONE) {
        if (lock(game) == STATUS_FAILED) {
            if (!is_game_over(errno))
                return (EXIT_FAILURE);
            print_game_over();
            return (EXIT_SUCCESS);
        }
        snapshot = *game->shared;
        if (unlock(game) == STATUS_FAILED)
            return (EXIT_FAILURE);
        now = time(NULL);
        if (now == (time_t)-1)
            return (EXIT_FAILURE);
        print_frame(&snapshot, now - snapshot.started, terminal);
        if (nanosleep(&g_refresh, NULL) == -1 && errno != EINTR)
            return (EXIT_FAILURE);
    }
    return (g_stop_reason == STOP_OUTPUT ? EXIT_FAILURE : EXIT_SUCCESS);
}

int main(int argc, char **argv) {
    t_game game;
    int status;

    (void)argv;
    if (buffer_output() == STATUS_FAILED)
        return (EXIT_FAILURE);
    if (argc != DISPLAY_ARGC) {
        report_display_usage();
        return (EXIT_FAILURE);
    }
    if (install_signals() == STATUS_FAILED) {
        report_error(NO_TEAM, FAILURE_SIGNALS, errno);
        return (EXIT_FAILURE);
    }
    if (wait_for_game(&game) == STATUS_FAILED) {
        if (g_stop_reason != STOP_NONE)
            return (EXIT_SUCCESS);
        report_error(NO_TEAM, FAILURE_OPEN, errno);
        return (EXIT_FAILURE);
    }
    status = watch(&game, isatty(STDOUT_FILENO));
    if (status == EXIT_FAILURE && g_stop_reason != STOP_OUTPUT)
        report_error(NO_TEAM, FAILURE_WATCH, errno);
    if (detach_game(&game) == STATUS_FAILED) {
        report_error(NO_TEAM, FAILURE_LEAVE, errno);
        return (EXIT_FAILURE);
    }
    return (status);
}
