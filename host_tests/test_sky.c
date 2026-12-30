/* Sun, moon and planets against dates everyone can look up. */
#include <assert.h>
#include <stdio.h>
#include "sky_calc.h"

static double apart(double a, double b) { double d = fabs(sky_wrap(a - b)); return d > 180 ? 360 - d : d; }

int main(void)
{
    float alt, az;
    assert(apart(sky_moon_phase(1712600460), 0) < 2);        /* solar eclipse, 2024-04-08 18:21 UTC */
    assert(apart(sky_moon_phase(1757268540), 180) < 2);      /* lunar eclipse, 2025-09-07 18:09 UTC */
    assert(apart(sky_moon_phase(1767434580), 180) < 2);      /* full moon, 2026-01-03 10:03 UTC */
    assert(apart(sky_sun_lon(1710903960), 0) < 0.1);         /* equinox, 2024-03-20 03:06 UTC */
    assert(apart(sky_planet_lon(SKY_EARTH, 1710903960), 180) < 0.5);      /* year 2000 zero point: 0.34 off */
    assert(apart(sky_planet_lon(SKY_JUPITER, 1604361600), sky_planet_lon(SKY_SATURN, 1604361600)) < 1);   /* in line, 2020-11-03 */
    assert(apart(sky_planet_lon(SKY_MARS, 1602633600), sky_planet_lon(SKY_EARTH, 1602633600)) < 1.5);     /* opposition, 2020-10-14 */
    /* Brussels, 2024-06-20: highest at 13:44 summer time, 62.6 degrees, due south; sets in the north-west */
    sky_look(sky_sun_lon(1718883840), 1718883840, 50.85, 4.35, &alt, &az);
    assert(fabsf(alt - 62.6f) < 0.5f && fabsf(az - 180) < 1.5f);
    sky_look(sky_sun_lon(1718913600), 1718913600, 50.85, 4.35, &alt, &az);      /* 20:00 UTC, sunset */
    assert(fabsf(alt) < 1.5f && az > 305 && az < 315);
    sky_look(sky_sun_lon(1718856000), 1718856000, 50.85, 4.35, &alt, &az);      /* 04:00 UTC, morning */
    assert(alt > 0 && alt < 8 && az > 50 && az < 65);
    puts("Sky: OK");
    return 0;
}
