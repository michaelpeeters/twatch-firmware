/* Raise to wake: arm movements against wrist_tilt.h; the positions were recorded on a V3 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "wrist_tilt.h"

typedef struct { double x, y, z; } pose_t;                   /* 1 = 1 g, left wrist */
static const pose_t HANG = { .95, .30, -.15 }, HANG2 = { .92, .40, 0 }, SIDE = { .92, .15, -.40 },
    READ[] = { { -.53, .23, -.87 }, { -.50, .27, -.88 }, { -.44, .27, -.91 }, { -.37, .35, -.91 }, { -.20, .35, -.97 } },
    FLAT = { 0, 0, -1 }, DESK = { .18, -.20, -1 };
#define NREAD (int)(sizeof READ / sizeof READ[0])

static wtilt_t w;
static uint32_t now = 1000;
static int fires, sens = 1, mir = 1;
static bool night;
static uint32_t at;

static void put(pose_t p, double noise, double g)
{
    #define N ((rand() / (double)RAND_MAX * 2 - 1) * noise)
    double l = sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
    now += 100;
    if (wtilt_step(&w, sens, night, (int)((mir * p.x / l * g + N) * 1024), (int)((p.y / l * g + N) * 1024), (int)((p.z / l * g + N) * 1024), now)) { fires++; at = now; }
}
static pose_t mix(pose_t a, pose_t b, double f) { return (pose_t){ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f }; }
static void hold(pose_t p, double ms, double noise) { for (int i = 0; i < ms / 100; i++) put(p, noise, 1); }
static void move(pose_t a, pose_t b, double ms, double noise)
{ int n = (int)(ms / 100); for (int i = 1; i <= n; i++) put(mix(a, b, (double)i / n), noise, 1); }
static void fresh(void) { w = (wtilt_t){ 0 }; fires = 0; if (mir < 0) w.arm = -1; }

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    /* the arm hanging or on a desk, raised at different speeds, then held; both wrists; by day also after a long rest */
    int miss[3] = { 0 }, tot = 0; uint32_t worst = 0;
    for (mir = -1; mir <= 1; mir += 2)
        for (int from = 0; from < 3; from++)
            for (int k = 0; k < NREAD; k++)
                for (int speed = 200; speed <= 1000; speed += 100)
                    for (int rest = 0; rest < 2; rest++, tot++)
                        for (sens = 0; sens < 3; sens++) {
                            pose_t a = from == 0 ? HANG : from == 1 ? HANG2 : DESK;
                            fresh(); w.idle = rest; hold(a, 3000, .03); fires = 0; move(a, READ[k], speed, .06);
                            uint32_t t0 = now; hold(READ[k], 1500, .03);
                            if (fires != 1) miss[sens]++;
                            else if (sens == 1 && at > t0 && at - t0 > worst) worst = at - t0;
                        }
    printf("raises: %d, missed low/medium/high %d/%d/%d, medium at most %u ms after the arm stops\n", tot, miss[0], miss[1], miss[2], (unsigned)worst);
    assert(miss[1] <= tot / 100 && miss[2] <= tot / 100 && worst <= 400);
    sens = 1; mir = 1;
    /* right wrist: recognised after the arm has hung for a few seconds, without being told */
    mir = -1; w = (wtilt_t){ 0 }; fires = 0; hold(HANG, 5000, .03); move(HANG, READ[1], 500, .05); hold(READ[1], 1000, .03); assert(fires == 1);
    mir = 1;
    /* shaken about for five seconds, then held still to read; and a second raise */
    fresh(); for (int i = 0; i < 50; i++) put(i & 2 ? HANG : FLAT, .3, 1.1);
    fires = 0; hold(READ[2], 1500, .04); assert(fires == 1);
    move(READ[2], HANG, 500, .05); hold(HANG, 2000, .03); move(HANG, READ[0], 500, .05); hold(READ[0], 1000, .03); assert(fires == 2);
    /* must stay dark: on the table for an hour, typing, held up for a minute, walking, screen down */
    sens = 2; fresh(); hold(FLAT, 3600000, .01); assert(fires == 0 && wtilt_period_ms(&w, now) == 200);
    sens = 1;
    fresh(); for (int i = 0; i < 36000; i++) put((pose_t){ .10 * sin(i * .7), .08 * sin(i * .5), -1 }, .06, 1);
    printf("typing for an hour: %d\n", fires); assert(fires <= 15);      /* 4 s each: costs next to nothing */
    fresh(); for (int i = 0; i < 36000; i++) put((pose_t){ 1, .3 + .5 * sin(i * .65), -.2 }, .12, 1 + .25 * sin(i * 1.3));
    assert(fires == 0);
    fresh(); hold(HANG, 2000, .03); move(HANG, READ[1], 500, .05); hold(READ[1], 60000, .04); assert(fires == 1);
    fresh(); hold(HANG, 2000, .03); move(HANG, (pose_t){ .4, -.3, .87 }, 500, .05); hold((pose_t){ .4, -.3, .87 }, 5000, .02); assert(fires == 0);
    /* asleep: small turns and a restless minute stay dark, a clear raise still works */
    for (sens = 0; sens < 3; sens++) {
        night = true; fresh(); hold(SIDE, 1800000, .01);
        for (int i = 0; i < 40; i++) {
            pose_t b = i % 4 == 0 ? FLAT : i % 4 == 1 ? DESK : i % 4 == 2 ? (pose_t){ .5, .55, -.67 } : (pose_t){ -.5, -.5, -.7 };
            pose_t c = i & 1 ? (pose_t){ .3, .2, -.93 } : b;
            move(c, b, 800, .05); hold(b, 240000, .01);
            if (i % 8 == 0) for (int j = 0; j < 200; j++) put(b, .1, 1);
            move(b, c, 800, .05); hold(c, 120000, .01);
        }
        printf("4 hours asleep, 80 small turns, sensitivity %d: lit %d times\n", sens, fires);
        assert(fires == 0);
        hold(HANG, 5000, .02); fires = 0; move(HANG, READ[1], 600, .05); hold(READ[1], 1500, .02); assert(fires == 1);
        night = false;
    }
    puts("Wrist: OK");
    return 0;
}
