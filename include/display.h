#pragma once

#include "ipc.h"
#include "lemipc.h"
#include "report.h"
#include <stdbool.h>
#include <time.h>

enum { DISPLAY_ARGC = 1, REFRESH_MS = 50 };

extern const struct timespec g_refresh;
