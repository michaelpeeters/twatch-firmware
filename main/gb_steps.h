/* gb_steps.h — splits the watch's daily step totals into what Gadgetbridge has
 * not received yet (header only, tested on the PC). */
#pragma once
#include <stdint.h>

typedef struct { int32_t day; uint32_t sent; } gb_steps_t;
#define GB_STEPS_INIT { .day = -1, .sent = 0 }

/* day = local day number; hist[0] = yesterday's total, hist[1] = the day before...
 * out[0] = new steps of today, out[d] = of d days ago. Returns the number of
 * entries of out, 0 the first time (steps before that are not reported). */
static inline int gb_steps_delta(gb_steps_t *s, int32_t day, uint32_t today, const uint32_t *hist, int nh, uint32_t *out)
{
    if (s->day < 0 || day < s->day) { s->day = day; s->sent = today; return 0; }
    int32_t back = day - s->day;
    int n = back > nh ? nh : (int)back;
    for (int d = 0; d <= n; d++) {
        uint32_t total = d ? hist[d - 1] : today, had = d == back ? s->sent : 0;
        out[d] = total > had ? total - had : 0;
    }
    if (back || today > s->sent) s->sent = today;
    s->day = day;
    return n + 1;
}
