#include "player.h"
#include "strategy.h"
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

const t_behavior g_behaviors[LEVEL_COUNT] = {
    [LEVEL_WANDERER] = {.talks = false, .chases = false},
    [LEVEL_HUNTER] = {.talks = false, .chases = true},
    [LEVEL_SQUAD] = {.talks = true, .chases = true},
};

const struct timespec g_tick = {.tv_sec = TICK_MS / MS_PER_S,
                                .tv_nsec = TICK_MS % MS_PER_S * NS_PER_MS};

static t_status fail(t_player *player, t_failure failure) {
    report_error(player->team, failure, errno);
    return (STATUS_FAILED);
}

static int abandon(t_player *player, t_failure failure) {
    report_error(player->team, failure, errno);
    if (detach_game(&player->game) == STATUS_FAILED)
        report_error(player->team, FAILURE_LEAVE, errno);
    return (EXIT_FAILURE);
}

static void keep_failure(t_player *player, t_failure failure) {
    player->failure = failure;
    player->error = errno;
}

static void record_failure(t_player *player, t_failure failure) {
    keep_failure(player, failure);
    g_stop_reason = STOP_ERROR;
}

static t_ending stop_game(t_shared *shared) {
    shared->stopping = true;
    return (ENDING_STOP);
}

static t_status join(t_player *player) {
    t_shared *shared;

    if (open_game(&player->game) == STATUS_FAILED)
        return (fail(player, FAILURE_OPEN));
    shared = player->game.shared;
    if (shared->stopping || !find_farthest_empty(&shared->board, &player->position)) {
        if (close_game(&player->game) == STATUS_FAILED)
            return (fail(player, FAILURE_UNLOCK));
        errno = EBUSY;
        return (fail(player, FAILURE_JOIN));
    }
    set_tile(&shared->board, player->position, player->team);
    shared->joined++;
    if (unlock(&player->game) == STATUS_FAILED) {
        abandon(player, FAILURE_UNLOCK);
        return (STATUS_FAILED);
    }
    if (player->game.created)
        report_game(EVENT_CREATED, player->team, &player->game);
    report_joined(player->team, player->position, player->level);
    return (STATUS_OK);
}

static void move(t_player *player, t_position to) {
    t_board *board = &player->game.shared->board;

    set_tile(board, player->position, EMPTY);
    set_tile(board, to, player->team);
    player->position = to;
}

static t_ending fail_mailbox(t_player *player, t_shared *shared) {
    record_failure(player, FAILURE_MAILBOX);
    return (stop_game(shared));
}

static t_ending play_turn(t_player *player, t_turn *turn) {
    t_shared *shared = player->game.shared;
    const t_behavior *behavior = &g_behaviors[player->level];
    t_mail mail;

    if (shared->stopping || g_stop_reason != STOP_NONE)
        return (stop_game(shared));
    player->killer = find_killer(&shared->board, player->position, player->team);
    if (player->killer != EMPTY)
        return (ENDING_DEATH);
    if (behavior->talks) {
        mail = receive_target(player->game.msgid, player->team, &turn->target);
        if (mail == MAIL_FAILED)
            return (fail_mailbox(player, shared));
        turn->received = mail == MAIL_DONE;
    }
    if (behavior->chases)
        turn->has_enemy =
            choose_target(&shared->board, player->team, player->position,
                          turn->received ? &turn->target.position : NULL, &turn->enemy);
    else
        move(player, wander(&shared->board, player->position, &player->heading));
    if (turn->has_enemy)
        move(player, choose_step(&shared->board, player->position, turn->enemy));
    if (turn->has_enemy && behavior->talks) {
        mail = send_target(player->game.msgid, player->team, turn->enemy);
        if (mail == MAIL_FAILED)
            return (fail_mailbox(player, shared));
        turn->sent = mail == MAIL_DONE;
    }
    turn->snapshot = shared->board;
    return (ENDING_NONE);
}

static void report_turn(const t_player *player, const t_turn *turn) {
    if (turn->received)
        report_target(player->team, &turn->target);
    if (!is_same(turn->from, player->position))
        report_move(player->team, turn->from, player->position);
    if (turn->sent)
        report_position(EVENT_TARGET_SENT, player->team, turn->enemy);
    print_board(&turn->snapshot, isatty(STDOUT_FILENO));
}

static t_status summarize(const t_shared *shared, t_summary *summary) {
    time_t now = time(NULL);

    if (now == (time_t)-1)
        return (STATUS_FAILED);
    *summary = (t_summary){.winner = shared->winner,
                           .deaths = shared->deaths,
                           .joined = shared->joined,
                           .winner_kills = kills_of(&shared->score, shared->winner),
                           .duration = now - shared->started};
    return (STATUS_OK);
}

static int leave(t_player *player, t_ending ending) {
    t_shared *shared = player->game.shared;
    t_game ids = player->game;
    t_summary summary;
    t_status summarized = STATUS_FAILED;
    int winner;
    bool is_last;
    bool is_victory;
    t_status left;

    set_tile(&shared->board, player->position, EMPTY);
    winner = sole_team(&shared->board);
    is_last = winner == EMPTY;
    is_victory = ending == ENDING_DEATH && !is_last && winner != MIXED;
    if (ending == ENDING_DEATH) {
        shared->deaths++;
        credit_kill(&shared->score, player->killer);
    }
    if (is_victory) {
        shared->stopping = true;
        shared->winner = winner;
    }
    if (is_last) {
        summarized = summarize(shared, &summary);
        if (summarized == STATUS_FAILED)
            keep_failure(player, FAILURE_CLOCK);
        left = remove_game(&player->game);
    } else
        left = close_game(&player->game);
    if (left == STATUS_FAILED)
        keep_failure(player, FAILURE_LEAVE);
    if (g_stop_reason != STOP_NONE)
        report_stop(player->team, g_stop_reason);
    if (ending == ENDING_DEATH)
        report_death(player->team, player->position, player->killer);
    if (is_victory)
        report_winner(player->team, winner);
    report_left(player->team);
    if (is_last && left == STATUS_OK)
        report_game(EVENT_REMOVED, player->team, &ids);
    if (summarized == STATUS_OK)
        report_summary(player->team, &summary);
    if (player->failure != FAILURE_NONE)
        report_error(player->team, player->failure, player->error);
    if (player->failure != FAILURE_NONE || g_stop_reason == STOP_OUTPUT)
        return (EXIT_FAILURE);
    return (EXIT_SUCCESS);
}

int play(int team, t_level level) {
    t_player player = {
        .team = team, .level = level, .heading = DIRECTION_UP, .failure = FAILURE_NONE};

    if (join(&player) == STATUS_FAILED)
        return (EXIT_FAILURE);
    while (true) {
        t_turn turn = {.from = player.position};
        t_ending ending;

        if (lock(&player.game) == STATUS_FAILED)
            return (abandon(&player, FAILURE_LOCK));
        ending = play_turn(&player, &turn);
        if (ending != ENDING_NONE)
            return (leave(&player, ending));
        if (unlock(&player.game) == STATUS_FAILED)
            return (abandon(&player, FAILURE_UNLOCK));
        report_turn(&player, &turn);
        if (nanosleep(&g_tick, NULL) == -1 && errno != EINTR)
            record_failure(&player, FAILURE_SLEEP);
    }
}
