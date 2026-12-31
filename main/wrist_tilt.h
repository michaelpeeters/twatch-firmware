/*
 * wrist_tilt.h — "I am looking at my watch", from the direction of gravity
 * (header only, tested on the PC: host_tests/test_wrist.c).
 *
 * Fires when the watch is held still close to the reading position AND it was
 * clearly further from that position a moment ago (0.4 to 2 s).
 *
 * The reading position was recorded on a real V3 (left wrist, five raises):
 * screen up, tilted towards the face, hand a little higher than the elbow.
 * Coming from a desk that is a turn of only 30 degrees, so what counts is the
 * direction of the turn, not just its size. While asleep a much larger turn is
 * needed; whether the wearer sleeps is decided in motion.c (hour and steps) and
 * here (little movement).
 *
 * Input: raw accelerometer of the V3, 1024 = 1 g, period 50 to 250 ms.
 *   screen up: z = -1; arm hanging, left wrist: x = +1; 6 o'clock side down: y = +1.
 */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define WT_HIST       32
#define WT_NEW_MS     400          /* "a moment ago" */
#define WT_OLD_MS     2000
#define WT_REST_MS    2500         /* no second trigger within this time */

/* the reading position, length 1; X is mirrored on the right wrist */
#define WT_VX         0.40f
#define WT_VY         0.30f
#define WT_VZ        (-0.866f)

typedef struct { float off; uint32_t t; } wtilt_s_t;
typedef struct {
    wtilt_s_t h[WT_HIST];          /* angle to the reading position, degrees */
    int16_t x, y, z;               /* previous sample */
    int n, pos, still;             /* samples kept, next slot, consecutive still samples */
    int arm;                       /* seen hanging: > 0 left wrist, < 0 right wrist */
    uint32_t last, fired, moved;   /* times of the last sample, trigger and movement */
    bool has_fired;
    float idle;                    /* 0 = moving like someone awake ... 1 = hardly moved for a long time */
} wtilt_t;

/* A turn of at least "gain" degrees towards the reading position must end within "zone" degrees
 * of it. A turn of only "gain2" (from a desk) must end closer: within "zone2".
 * jerk: largest change per axis between two samples */
typedef struct { float zone, gain, zone2, gain2; int jerk; } wtilt_conf_t;
static const wtilt_conf_t WTILT_CONF[3] = {
    { 32, 35, 16, 24, 130 },       /* low */
    { 40, 28, 20, 17, 190 },       /* medium */
    { 50, 20, 25, 13, 280 },       /* high */
};
static const wtilt_conf_t WTILT_ASLEEP = { 25, 45, 0, 180, 130 };
#define WT_FAR_N      3            /* that many samples further away, so that one jolt is not a turn */

/* asleep = the caller thinks it may be (night, no steps) and the arm moved less than 15 % of
 * the time, average over 5 minutes. Turning over must not end it, getting up does. */
#define WT_IDLE_MS    300000.0f
#define WT_IDLE       0.85f

static inline int wt_abs(int v) { return v < 0 ? -v : v; }

static inline bool wtilt_step(wtilt_t *w, int sens, bool night, int x, int y, int z, uint32_t now)
{
    const wtilt_conf_t *c = &WTILT_CONF[sens < 0 ? 0 : sens > 2 ? 2 : sens];
    if (w->n) {
        int d = wt_abs(x - w->x), dy = wt_abs(y - w->y), dz = wt_abs(z - w->z);
        if (dy > d) d = dy;
        if (dz > d) d = dz;
        if (d > 60) w->moved = now;
        uint32_t dt = now - w->last < 1000 ? now - w->last : 1000;     /* a gap, e.g. after quiet mode */
        w->idle += ((d > 60 ? 0 : 1) - w->idle) * (float)dt / WT_IDLE_MS;
        c = night && w->idle > WT_IDLE ? &WTILT_ASLEEP : c;
        w->still = d <= c->jerk && now - w->last <= 300 ? w->still + 1 : 0;
    } else {
        w->moved = now;
    }

    if (x > 700 && w->arm < 600) w->arm++;
    if (x < -700 && w->arm > -600) w->arm--;
    float g = sqrtf((float)x * x + (float)y * y + (float)z * z);
    float dot = g > 1 ? ((w->arm >= 0 ? -WT_VX : WT_VX) * x + WT_VY * y + WT_VZ * z) / g : 0;
    float off = acosf(dot > 1 ? 1 : dot < -1 ? -1 : dot) * 57.2958f;
    bool calm = g > 850 && g < 1230;                               /* 0.83 to 1.2 g: gravity alone */

    bool fire = false;
    if (w->still >= 2 && calm && off <= c->zone && !(w->has_fired && now - w->fired < WT_REST_MS)) {
        float gain = off <= c->zone2 ? c->gain2 : c->gain;
        int far = 0;
        for (int i = 0; i < w->n; i++) {
            uint32_t age = now - w->h[i].t;
            if (age >= WT_NEW_MS && age <= WT_OLD_MS && w->h[i].off - off >= gain) far++;
        }
        fire = far >= WT_FAR_N;
    }
    if (fire) w->n = w->pos = w->still = 0;     /* the same raise must not count twice */
    w->h[w->pos] = (wtilt_s_t){ off, now };
    w->pos = (w->pos + 1) % WT_HIST;
    if (w->n < WT_HIST) w->n++;
    w->x = (int16_t)x; w->y = (int16_t)y; w->z = (int16_t)z; w->last = now;
    if (fire) { w->fired = now; w->has_fired = true; }
    return fire;
}

/* Next sampling period: quick while the arm moves, slower after 20 s at rest */
static inline uint32_t wtilt_period_ms(const wtilt_t *w, uint32_t now)
{
    return now - w->moved > 20000 ? 200 : 100;
}
