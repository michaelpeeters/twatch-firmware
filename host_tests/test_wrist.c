/* Raise to wake: synthetic arm movements against wrist_tilt.h */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "wrist_tilt.h"

static wtilt_t w;
static uint32_t now = 1000;
static int fires;
static uint32_t at;

/* screen direction: tilt = angle from horizontal, roll around it, noise in mg */
static void put(int sens, double tilt, double roll, double noise, double g)
{
    double t = tilt * M_PI / 180, r = roll * M_PI / 180;
    #define N ((rand() / (double)RAND_MAX * 2 - 1) * noise)
    int x = (int)((sin(t) * cos(r) * g + N) * 1024), y = (int)((sin(t) * sin(r) * g + N) * 1024), z = -(int)((cos(t) * g + N) * 1024);
    now += 100;
    if (wtilt_step(&w, sens, x, y, z, now)) { fires++; at = now; }
}
static void hold(int s, double tilt, double roll, double ms, double noise) { for (int i = 0; i < ms / 100; i++) put(s, tilt, roll, noise, 1); }
static void move(int s, double a, double b, double roll, double ms, double noise)
{ int n = (int)(ms / 100); for (int i = 1; i <= n; i++) put(s, a + (b - a) * i / n, roll, noise, 1); }
static void fresh(void) { w = (wtilt_t){ 0 }; fires = 0; }

int main(void)
{
    /* arm hanging, raised at different speeds, held with a slight tremor */
    setvbuf(stdout, NULL, _IONBF, 0);
    int miss[3] = { 0 }, tot = 0; uint32_t worst = 0;
    for (int speed = 200; speed <= 1000; speed += 100)
        for (int end = 0; end <= 40; end += 10)
            for (int roll = 0; roll < 360; roll += 45, tot++)
                for (int s = 0; s < 3; s++) {
                    fresh(); hold(s, 92, roll, 3000, .03); move(s, 92, end, roll, speed, .06);
                    uint32_t t0 = now; hold(s, end, roll, 1500, .03);
                    if (fires != 1) miss[s]++;
                    else if (s == 1 && at > t0 && at - t0 > worst) worst = at - t0;
                }
    printf("raises: %d, missed low/medium/high %d/%d/%d, medium at most %u ms after the arm stops\n", tot, miss[0], miss[1], miss[2], (unsigned)worst);
    assert(miss[1] == 0 && miss[2] == 0 && miss[0] <= tot / 20 && worst <= 400);
    /* from the keyboard (flat) to tilted towards the face */
    fresh(); hold(1, 5, 90, 3000, .02); move(1, 5, 40, 90, 400, .04); hold(1, 40, 90, 1000, .03); assert(fires == 1);
    /* raised a second time after lowering the arm */
    move(1, 40, 92, 90, 500, .05); hold(1, 92, 90, 2000, .03); move(1, 92, 25, 90, 500, .05); hold(1, 25, 90, 1000, .03); assert(fires == 2);
    /* must stay dark: on the table for an hour, typing, held up for a minute, walking, waving */
    fresh(); hold(2, 0, 0, 3600000, .01); assert(fires == 0 && wtilt_period_ms(&w, now) == 200);
    fresh(); for (int i = 0; i < 36000; i++) put(1, 8 + 6 * sin(i * .7), 90, .06, 1);
    assert(fires == 0);
    fresh(); for (int i = 0; i < 36000; i++) put(1, 90 + 28 * sin(i * .65), 0, .12, 1 + .25 * sin(i * 1.3));
    assert(fires == 0);
    fresh(); for (int i = 0; i < 36000; i++) put(1, 60 + 60 * sin(i * .9), 0, .1, 1);
    printf("waving for an hour: %d\n", fires); assert(fires < 40);
    fresh(); hold(1, 92, 0, 2000, .03); move(1, 92, 20, 0, 500, .05); hold(1, 20, 0, 60000, .04); assert(fires == 1);
    /* asleep: turning over a little now and then stays dark, a real raise still works */
    for (int s = 0; s < 3; s++) {
        fresh(); hold(s, 45, 90, 1800000, .01);
        for (int i = 0; i < 40; i++) { move(s, 45, 8, 90, 800, .05); hold(s, 8, 90, 240000, .01); move(s, 8, 45, 90, 800, .05); hold(s, 45, 90, 240000, .01); }
        printf("5 hours asleep, 80 turns of 37 degrees, sensitivity %d: lit %d times\n", s, fires);
        assert(fires == 0);
        hold(s, 85, 90, 5000, .02); fires = 0; move(s, 85, 20, 90, 600, .05); hold(s, 20, 90, 1500, .02); assert(fires == 1);
    }
    /* awake again after moving about for a minute: the small raise from the keyboard counts */
    for (int i = 0; i < 600; i++) put(1, 30 + 25 * sin(i * .9), 90, .08, 1);
    hold(1, 5, 90, 3000, .02); fires = 0; move(1, 5, 40, 90, 400, .04); hold(1, 40, 90, 1000, .03); assert(fires == 1);
    puts("Wrist: OK");
    return 0;
}
