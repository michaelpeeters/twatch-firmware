/*
 * alarm_calc.h — alarm arithmetic without hardware (header only, tested on the
 * PC: host_tests/test_alarm.c). "Local" = UTC + time zone, in seconds.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* repeat: one bit per day as in Gadgetbridge, Monday = 1 ... Sunday = 64; 0 = once */
#define ALARM_ONCE     0
#define ALARM_WEEKDAYS 0x1F
#define ALARM_DAILY    0x7F

typedef struct {
    uint8_t h, m, rep;
    uint8_t on;
    uint8_t rang;                  /* rang once and switched itself off */
} alarm_t;

/* Monday = 0; 1970-01-01 was a Thursday */
static inline int alarm_weekday(int64_t local) { return (int)((local / 86400 + 3) % 7); }

/* First ring strictly after `after`; 0 = none. which: index of that alarm. */
static inline int64_t alarm_next(const alarm_t *a, int n, int64_t after, int *which)
{
    int64_t best = 0;
    for (int i = 0; i < n; i++) {
        if (!a[i].on) continue;
        for (int d = 0; d <= 7; d++) {
            int64_t t = (after / 86400 + d) * 86400 + a[i].h * 3600 + a[i].m * 60;
            if (t <= after || (a[i].rep && !(a[i].rep >> alarm_weekday(t) & 1))) continue;
            if (!best || t < best) { best = t; if (which) *which = i; }
            break;
        }
    }
    return best;
}

/* Alarm `which` rings: one-time alarms at that same time are done too, or the second
 * one (say the watch's own next to the phone's) would ring a day later.
 * True if something changed. */
static inline bool alarm_done(alarm_t *a, int n, int which)
{
    bool changed = false;
    uint8_t h = a[which].h, m = a[which].m;
    for (int i = 0; i < n; i++)
        if (a[i].on && !a[i].rep && a[i].h == h && a[i].m == m) { a[i].on = 0; a[i].rang = 1; changed = true; }
    return changed;
}

/* Alarms from the phone: GB({"t":"alarm","d":[{"h":6,"m":30,"rep":0,"on":true},...]}).
 * Returns the number read, -1 if the line is something else. */
static inline int alarm_parse(const char *s, size_t len, alarm_t *out, int max)
{
    const char *end = s + len, *p = s;
    char b[96];
    size_t k = len < sizeof(b) - 1 ? len : sizeof(b) - 1;      /* the type comes first */
    memcpy(b, s, k);
    b[k] = 0;
    if (!strstr(b, "\"t\":\"alarm\"")) return -1;
    while (p < end && *p != '[') p++;
    if (p == end) return -1;
    int n = 0;
    while (n < max) {
        while (p < end && *p != '{' && *p != ']') p++;
        if (p == end || *p == ']') break;
        const char *q = p;
        while (q < end && *q != '}') q++;
        k = (size_t)(q - p) < sizeof(b) - 1 ? (size_t)(q - p) : sizeof(b) - 1;
        memcpy(b, p, k);
        b[k] = 0;
        const char *h = strstr(b, "\"h\":"), *m = strstr(b, "\"m\":"), *r = strstr(b, "\"rep\":"), *o = strstr(b, "\"on\":");
        if (h && m) {
            int hh = atoi(h + 4), mm = atoi(m + 4);
            if (hh >= 0 && hh < 24 && mm >= 0 && mm < 60)
                out[n++] = (alarm_t){ .h = (uint8_t)hh, .m = (uint8_t)mm, .rep = r ? (uint8_t)(atoi(r + 6) & 0x7F) : 0,
                                      .on = !o || strncmp(o + 5, "false", 5) != 0 };
        }
        p = q;
    }
    return n;
}

/* The phone keeps showing a one-time alarm as active after it rang here: when it
 * sends the same list again, that alarm must not ring a second time. */
static inline void alarm_merge(alarm_t *fresh, int n, const alarm_t *old, int old_n)
{
    for (int i = 0; i < n; i++)
        for (int j = 0; j < old_n; j++)
            if (fresh[i].on && !fresh[i].rep && old[j].rang && old[j].h == fresh[i].h && old[j].m == fresh[i].m && !old[j].rep) {
                fresh[i].on = 0;
                fresh[i].rang = 1;
            }
}

/* Offset of central Europe in minutes: summer time from the last Sunday of March
 * to the last Sunday of October, at 01:00 UTC. The phone normally sends the
 * offset; this covers a night with Bluetooth off. */
static inline int eu_offset_min(time_t utc)
{
    struct tm tm;
    gmtime_r(&utc, &tm);
    if (tm.tm_mon < 2 || tm.tm_mon > 9) return 60;
    if (tm.tm_mon > 2 && tm.tm_mon < 9) return 120;
    int last_sunday = 31 - (tm.tm_wday + 31 - tm.tm_mday) % 7;       /* March and October have 31 days */
    bool after = tm.tm_mday > last_sunday || (tm.tm_mday == last_sunday && tm.tm_hour >= 1);
    return (tm.tm_mon == 2) == after ? 120 : 60;
}
