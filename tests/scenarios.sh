#!/bin/sh
set -u

LEMIPC=${LEMIPC:-./lemipc}
LEMIPC_DISPLAY=${LEMIPC_DISPLAY:-./lemipc_display}
POLL=0.1
TIMEOUT_POLLS=200
failures=0
GREEN=
RED=
RESET=
if [ -t 1 ]; then
    GREEN=$(printf '\033[32m')
    RED=$(printf '\033[31m')
    RESET=$(printf '\033[0m')
fi
dir=

no_ipc_left() {
    [ -z "$(ipcs -m -s -q | awk '$1 ~ /^0x/')" ]
}

launch() {
    name=$1
    out=$2
    shift 2
    (
        "$@" >"$out" 2>"$dir/$name.err" &
        echo $! >"$dir/$name.pid"
        wait $!
        echo $? >"$dir/$name.status"
    ) &
    until [ -s "$dir/$name.pid" ]; do sleep "$POLL"; done
}

start() {
    launch "$1" "${3:-$dir/$1.out}" "$LEMIPC" $2
}

start_display() {
    launch "$1" "$dir/$1.out" "$LEMIPC_DISPLAY"
}

has_output() {
    grep -q "$2" "$dir/$1.out"
}

wait_output() {
    within_timeout has_output "$1" "$2"
}

pid_of() {
    cat "$dir/$1.pid"
}

within_timeout() {
    polls=0
    until "$@"; do
        polls=$((polls + 1))
        [ "$polls" -lt "$TIMEOUT_POLLS" ] || return 1
        sleep "$POLL"
    done
}

has_event() {
    grep -q "$2" "$dir/$1.err"
}

has_exited() {
    [ -s "$dir/$1.status" ]
}

wait_event() {
    within_timeout has_event "$1" "$2"
}

wait_exit() {
    within_timeout has_exited "$1"
}

exit_status() {
    cat "$dir/$1.status"
}

interrupt() {
    kill -INT "$(pid_of "$1")"
}

count_events() {
    cat "$dir"/*.err | grep -c "$1"
}

scenario_rejects_bad_usage() {
    ! "$LEMIPC" "" 2>/dev/null >/dev/null || return 1
    for arguments in abc 0 -1 1a 1234567890 "1 3" "1 x" "1 -1" "1 2 3"; do
        if "$LEMIPC" $arguments 2>/dev/null >/dev/null; then return 1; fi
    done
    no_ipc_left
}

scenario_lone_player_stops_on_ctrl_c() {
    start a 1
    wait_event a "event=joined" &&
        interrupt a &&
        wait_exit a &&
        has_event a "event=created" &&
        [ -s "$dir/a.out" ] &&
        ! has_event a "event=victory" &&
        has_event a "event=stop_requested.*reason=signal" &&
        [ "$(count_events "event=removed")" -eq 1 ] &&
        [ "$(exit_status a)" -eq 0 ] &&
        no_ipc_left
}

scenario_concurrent_start_creates_one_game() {
    start a 1
    start b 2
    start c 1
    start d 2
    for player in a b c d; do wait_event "$player" "event=joined" || return 1; done
    [ "$(count_events "event=created")" -eq 1 ] &&
        [ "$(cat "$dir"/*.err | grep -h "event=joined" | sed 's/.* x=/x=/' | sort -u | wc -l)" -eq 4 ] &&
        { interrupt a 2>/dev/null || true; } &&
        for player in a b c d; do wait_exit "$player" || return 1; done &&
        [ "$(count_events "event=removed")" -eq 1 ] &&
        no_ipc_left
}

scenario_two_attackers_kill_a_lone_player() {
    start a 1
    wait_event a "event=joined.*x=0 y=0" || return 1
    start b 2
    wait_event b "event=joined.*x=9 y=9" || return 1
    start c 2
    wait_event c "event=joined" || return 1
    for player in a b c; do wait_exit "$player" || return 1; done
    has_event c "event=target_received.*from_pid=$(pid_of b) " &&
        has_event a "event=move" &&
        has_event b "event=move" &&
        has_event a "event=death.*killer=2" &&
        has_event a "event=victory.*winner=2" &&
        [ "$(count_events "event=removed")" -eq 1 ] &&
        [ "$(count_events "event=summary.*winner=2 winner_kills=1 deaths=1 joined=3 ")" -eq 1 ] &&
        no_ipc_left
}

scenario_hunters_chase_without_messages() {
    start a "1 1"
    wait_event a "event=joined.*level=1" || return 1
    start b "2 1"
    wait_event b "event=joined.*level=1" &&
        wait_event a "event=move" &&
        wait_event b "event=move" &&
        interrupt a &&
        wait_exit a &&
        wait_exit b &&
        ! grep -q "event=target_" "$dir/a.err" "$dir/b.err" &&
        no_ipc_left
}

scenario_wanderer_moves_without_targets() {
    start a "1 0"
    wait_event a "event=joined.*level=0" &&
        wait_event a "event=move" &&
        interrupt a &&
        wait_exit a &&
        ! has_event a "event=target_" &&
        no_ipc_left
}

scenario_board_size_is_set_at_build_time() {
    make -s NAME="$dir/small" BUILD="$dir/build" BOARD_WIDTH=5 BOARD_HEIGHT=3 "$dir/small" \
        >/dev/null || return 1
    launch a "$dir/a.out" "$dir/small" 1
    wait_event a "event=joined" || return 1
    within_timeout has_output a "^\$" || return 1
    ! "$LEMIPC" 2 >/dev/null 2>"$dir/mismatch.err" &&
        grep -q "event=error.*failure=open_game" "$dir/mismatch.err" &&
        [ "$(head -1 "$dir/a.out")" = "  1  .  .  .  ." ] &&
        [ "$(sed -n 4p "$dir/a.out")" = "" ] &&
        interrupt a &&
        wait_exit a &&
        no_ipc_left
}

scenario_display_waits_for_a_game() {
    start_display d
    ! has_exited d && no_ipc_left || return 1
    start a 1
    wait_output d "team  *1: 1 alive" &&
        interrupt d &&
        wait_exit d &&
        [ "$(exit_status d)" -eq 0 ] &&
        interrupt a &&
        wait_exit a &&
        no_ipc_left
}

scenario_display_follows_without_stopping_the_game() {
    start a 1
    wait_event a "event=joined" || return 1
    start_display d
    wait_output d "team  *1: 1 alive" &&
        interrupt d &&
        wait_exit d &&
        [ "$(exit_status d)" -eq 0 ] &&
        ! has_exited a &&
        ! no_ipc_left &&
        interrupt a &&
        wait_exit a &&
        no_ipc_left
}

scenario_display_shows_the_winner() {
    start a 1
    wait_event a "event=joined" || return 1
    start_display d
    start b 2
    wait_event b "event=joined" || return 1
    start c 2
    for player in a b c d; do wait_exit "$player" || return 1; done
    has_output d "team 2 wins" &&
        has_output d "game over" &&
        [ "$(exit_status d)" -eq 0 ] &&
        no_ipc_left
}

scenario_ctrl_c_on_a_joiner_stops_the_game() {
    start a 1
    wait_event a "event=joined" || return 1
    start b 2
    wait_event b "event=joined" &&
        interrupt b &&
        wait_exit a &&
        wait_exit b &&
        [ "$(count_events "event=removed")" -eq 1 ] &&
        no_ipc_left
}

scenario_broken_output_stops_the_game() {
    start a 1
    wait_event a "event=joined" || return 1
    start b 2 /dev/full
    wait_exit b &&
        wait_exit a &&
        has_event b "event=stop_requested.*reason=output" &&
        [ "$(exit_status b)" -ne 0 ] &&
        [ "$(count_events "event=removed")" -eq 1 ] &&
        no_ipc_left
}

cleanup() {
    for file in "$dir"/*.pid; do
        [ -e "$file" ] && kill -KILL "$(cat "$file")" 2>/dev/null
    done
    wait
    ipcrm --all 2>/dev/null
    rm -rf "$dir"
}

run() {
    dir=$(mktemp -d)
    if no_ipc_left && "$1"; then
        echo "${GREEN}PASS${RESET} ${1#scenario_}"
    else
        echo "${RED}FAIL${RESET} ${1#scenario_}"
        for file in "$dir"/*.err; do [ -e "$file" ] && sed "s|^|  $(basename "$file"): |" "$file" | tail -5; done
        failures=$((failures + 1))
    fi
    cleanup
}

run scenario_rejects_bad_usage
run scenario_lone_player_stops_on_ctrl_c
run scenario_concurrent_start_creates_one_game
run scenario_two_attackers_kill_a_lone_player
run scenario_ctrl_c_on_a_joiner_stops_the_game
run scenario_broken_output_stops_the_game
run scenario_hunters_chase_without_messages
run scenario_wanderer_moves_without_targets
run scenario_board_size_is_set_at_build_time
run scenario_display_waits_for_a_game
run scenario_display_follows_without_stopping_the_game
run scenario_display_shows_the_winner

[ "$failures" -eq 0 ]
