/*
 * wrist_tilt.h — "I am looking at my watch", from the direction of gravity
 * (header only, tested on the PC: host_tests/test_wrist.c).
 *
 * Fires when the watch is held still with the screen facing up AND it pointed
 * clearly elsewhere a moment ago (0.4 to 1.6 s). An arm resting on a table, a
 * swinging arm or a watch lying around never satisfies both. The Bosch gesture
 * was tried first: it missed raises, and it cannot be tuned.
 *
 * Input: raw accelerometer, 1024 = 1 g, any sampling period of 50 to 250 ms.
 * Only the Z axis (through the screen) has a fixed role, so the orientation of
 * X and Y on the board does not matter.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define WT_HIST       32
#define WT_NEW_MS     400          /* "a moment ago" */
#define WT_OLD_MS     1600
#define WT_REST_MS    2500         /* no second trigger within this time */

typedef struct { int16_t x, y, z; uint32_t t; } wtilt_s_t;
typedef struct {
    wtilt_s_t h[WT_HIST];
    int n, pos, still;             /* samples kept, next slot, consecutive still samples */
    uint32_t fired, moved;         /* times of the last trigger and of the last movement */
    bool has_fired;
    float idle;                    /* 0 = moving like someone awake ... 1 = hardly moved for a long time */
} wtilt_t;

/* zmin: screen within acos(zmin/1024) of horizontal; cosd: cosine (x 1024) of the
 * smallest change of direction; jerk: largest change per axis between two samples */
typedef struct { int zmin, cosd, jerk; } wtilt_conf_t;
static const wtilt_conf_t WTILT_CONF[3] = {
    { 740, 784, 120 },             /* low: 44 degrees, change of 40, very still */
    { 620, 906, 190 },             /* medium: 53 degrees, change of 28 */
    { 500, 962, 280 },             /* high: 61 degrees, change of 20 */
};

/* Asleep, or an arm that has hardly moved for some ten minutes: small turns must not light the
 * screen. Moving less than 4 % of the time (average over 5 minutes) asks for a clear raise. */
#define WT_IDLE_MS    300000.0f
#define WT_IDLE       0.96f
#define WT_IDLE_COSD  658          /* 50 degrees */
#define WT_IDLE_ZMIN  740          /* 44 degrees */

static inline int wt_abs(int v) { return v < 0 ? -v : v; }

static inline bool wtilt_step(wtilt_t *w, int sens, int x, int y, int z, uint32_t now)
{
    const wtilt_conf_t *c = &WTILT_CONF[sens < 0 ? 0 : sens > 2 ? 2 : sens];
    bool fire = false;
    int cosd = c->cosd, zmin = c->zmin;
    if (w->n) {
        const wtilt_s_t *p = &w->h[(w->pos + WT_HIST - 1) % WT_HIST];
        int d = wt_abs(x - p->x), dy = wt_abs(y - p->y), dz = wt_abs(z - p->z);
        if (dy > d) d = dy;
        if (dz > d) d = dz;
        if (d > 60) w->moved = now;
        uint32_t dt = now - p->t < 1000 ? now - p->t : 1000;       /* not polled while the screen is on */
        w->idle += ((d > 60 ? 0 : 1) - w->idle) * (float)dt / WT_IDLE_MS;
        if (w->idle > WT_IDLE) {
            if (cosd > WT_IDLE_COSD) cosd = WT_IDLE_COSD;
            if (zmin < WT_IDLE_ZMIN) zmin = WT_IDLE_ZMIN;
        }
        w->still = d <= c->jerk && now - p->t <= 300 ? w->still + 1 : 0;
    } else {
        w->moved = now;
    }
    int64_t m2 = (int64_t)x * x + (int64_t)y * y + (int64_t)z * z;
    bool calm = m2 > 720000 && m2 < 1510000;                       /* 0.83 to 1.2 g: gravity alone */
    if (w->still >= 2 && calm && wt_abs(z) >= zmin && !(w->has_fired && now - w->fired < WT_REST_MS)) {
        for (int i = 0; i < w->n && !fire; i++) {
            const wtilt_s_t *p = &w->h[i];
            uint32_t age = now - p->t;
            if (age < WT_NEW_MS || age > WT_OLD_MS) continue;
            int64_t dot = (int64_t)x * p->x + (int64_t)y * p->y + (int64_t)z * p->z;
            int64_t q2 = (int64_t)p->x * p->x + (int64_t)p->y * p->y + (int64_t)p->z * p->z;
            /* cos(angle) < cosd/1024, without a square root */
            fire = dot <= 0 || dot * dot / 1024 * 1024 < m2 * q2 / (1024 * 1024) * cosd * cosd;
        }
    }
    if (fire) w->n = w->pos = w->still = 0;     /* the same raise must not count twice */
    w->h[w->pos] = (wtilt_s_t){ (int16_t)x, (int16_t)y, (int16_t)z, now };
    w->pos = (w->pos + 1) % WT_HIST;
    if (w->n < WT_HIST) w->n++;
    if (fire) { w->fired = now; w->has_fired = true; }
    return fire;
}

/* Next sampling period: quick while the arm moves, slower after 20 s at rest */
static inline uint32_t wtilt_period_ms(const wtilt_t *w, uint32_t now)
{
    return now - w->moved > 20000 ? 200 : 100;
}
