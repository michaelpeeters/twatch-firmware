/* saver.h — when to propose saving power. Pure calculation, tested on a PC (host_tests/test_saver.c). */
#pragma once
#include <stdbool.h>

#define SAVER_ASK_PCT   15
#define SAVER_REARM_PCT 25

typedef struct { bool asked; } saver_t;

/* true once per discharge, when the battery gets low; never on the charger or in quiet mode */
static inline bool saver_ask(saver_t *s, int pct, bool plugged, bool quiet)
{
    if (plugged || pct >= SAVER_REARM_PCT) { s->asked = false; return false; }
    if (s->asked || quiet || pct <= 0 || pct > SAVER_ASK_PCT) return false;   /* 0: not measured yet */
    return s->asked = true;
}
