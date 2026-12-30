/* saver.h — when to start saving power. Pure calculation, tested on a PC (host_tests/test_saver.c). */
#pragma once
#include <stdbool.h>

#define SAVER_START_PCT 15
#define SAVER_REARM_PCT 25

typedef struct { bool done; } saver_t;

/* true once per discharge, when the battery gets low; never on the charger or in quiet mode.
 * Once, so that ending it by hand holds until the next charge. */
static inline bool saver_start(saver_t *s, int pct, bool plugged, bool quiet)
{
    if (plugged || pct >= SAVER_REARM_PCT) { s->done = false; return false; }
    if (s->done || quiet || pct <= 0 || pct > SAVER_START_PCT) return false;   /* 0: not measured yet */
    return s->done = true;
}
