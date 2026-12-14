#include "lemipc.h"

volatile sig_atomic_t g_stop_reason = STOP_NONE;
const int g_stop_signals[STOP_SIGNAL_COUNT] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};
char g_stdout_buffer[BUFSIZ];
char g_stderr_buffer[BUFSIZ];

static void request_stop(int signal_number) {
    (void)signal_number;
    g_stop_reason = STOP_SIGNAL;
}

t_status install_signals(void) {
    /* No SA_RESTART: after the handler, a blocked semop or nanosleep returns to the code
       with EINTR instead of going back to sleep, so the loop sees g_stop_reason at once. */
    struct sigaction action = {.sa_handler = request_stop};

    if (sigemptyset(&action.sa_mask) == -1)
        return (STATUS_FAILED);
    for (int i = 0; i < STOP_SIGNAL_COUNT; i++)
        if (sigaction(g_stop_signals[i], &action, NULL) == -1)
            return (STATUS_FAILED);
    /* A write to a closed pipe would kill us with SIGPIPE; ignored, it fails with EPIPE. */
    action.sa_handler = SIG_IGN;
    if (sigaction(SIGPIPE, &action, NULL) == -1)
        return (STATUS_FAILED);
    return (STATUS_OK);
}

/* stdout: one write per board at fflush. stderr: one write per event line, so lines from
   several players never mix. */
t_status buffer_output(void) {
    if (setvbuf(stdout, g_stdout_buffer, _IOFBF, sizeof(g_stdout_buffer)) != 0 ||
        setvbuf(stderr, g_stderr_buffer, _IOLBF, sizeof(g_stderr_buffer)) != 0)
        return (STATUS_FAILED);
    return (STATUS_OK);
}
