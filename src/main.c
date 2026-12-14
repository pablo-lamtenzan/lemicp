#include "lemipc.h"
#include "libft.h"
#include "player.h"
#include "report.h"
#include <errno.h>
#include <stdlib.h>

static int parse_number(const char *text) {
    int length = 0;

    while (ft_isdigit(text[length]))
        length++;
    if (length == 0 || length > NUMBER_MAX_DIGITS || text[length] != '\0')
        return (NO_NUMBER);
    return (ft_atoi(text));
}

int main(int argc, char **argv) {
    int team;
    int level = LEVEL_SQUAD;

    if (buffer_output() == STATUS_FAILED)
        return (EXIT_FAILURE);
    if (argc < MIN_ARGC || argc > MAX_ARGC) {
        report_usage();
        return (EXIT_FAILURE);
    }
    team = parse_number(argv[TEAM_ARG]);
    if (argc == MAX_ARGC)
        level = parse_number(argv[LEVEL_ARG]);
    if (team < TEAM_MIN || level == NO_NUMBER || level >= LEVEL_COUNT) {
        report_usage();
        return (EXIT_FAILURE);
    }
    if (install_signals() == STATUS_FAILED) {
        report_error(team, FAILURE_SIGNALS, errno);
        return (EXIT_FAILURE);
    }
    return (play(team, level));
}
