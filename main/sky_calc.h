/* sky_calc.h — where the sun, the moon and the planets are. Header only, tested on a PC
 * (host_tests/test_sky.c). Good to about a degree (moon: a few), plenty for a picture. */
#pragma once
#include <math.h>
#include <time.h>

#define SKY_RAD (3.14159265358979 / 180)
enum { SKY_MERCURY, SKY_VENUS, SKY_EARTH, SKY_MARS, SKY_JUPITER, SKY_SATURN, SKY_PLANETS };

static inline double sky_days(time_t utc) { return (double)utc / 86400.0 - 10957.5; }     /* since J2000 */
static inline double sky_wrap(double deg) { deg = fmod(deg, 360); return deg < 0 ? deg + 360 : deg; }

static inline double sky_sun_lon(time_t utc)                     /* ecliptic, degrees */
{
    double d = sky_days(utc), g = fmod(357.529 + 0.98560028 * d, 360) * SKY_RAD;
    return sky_wrap(280.459 + 0.98564736 * d + 1.915 * sin(g) + 0.020 * sin(2 * g));
}

/* the largest terms only */
static inline double sky_moon_lon(time_t utc)
{
    double d = sky_days(utc);
    double l = 218.316 + 13.176396 * d, m = fmod(134.963 + 13.064993 * d, 360) * SKY_RAD;
    double e = fmod(297.850 + 12.190749 * d, 360) * SKY_RAD, g = fmod(357.529 + 0.98560028 * d, 360) * SKY_RAD;
    return sky_wrap(l + 6.289 * sin(m) + 1.274 * sin(2 * e - m) + 0.658 * sin(2 * e) + 0.214 * sin(2 * m) - 0.186 * sin(g));
}

/* 0 = new, 90 = first quarter, 180 = full */
static inline double sky_moon_phase(time_t utc) { return sky_wrap(sky_moon_lon(utc) - sky_sun_lon(utc)); }

/* height above the horizon and compass direction (90 = east), degrees, of a point on the ecliptic */
static inline void sky_look(double lon_ecl, time_t utc, double lat, double lon, float *alt, float *az)
{
    double l = lon_ecl * SKY_RAD, e = 23.439 * SKY_RAD, la = lat * SKY_RAD;
    double dec = asin(sin(e) * sin(l)), ra = atan2(cos(e) * sin(l), cos(l));
    double h = fmod(18.697374558 + 24.06570982441908 * sky_days(utc), 24) * 15 * SKY_RAD + lon * SKY_RAD - ra;
    *alt = (float)(asin(sin(la) * sin(dec) + cos(la) * cos(dec) * cos(h)) / SKY_RAD);
    *az = (float)sky_wrap(atan2(sin(h), cos(h) * sin(la) - tan(dec) * cos(la)) / SKY_RAD + 180);
}

/* direction of a planet seen from above the sun, degrees */
static inline double sky_planet_lon(int p, time_t utc)
{
    static const struct { double l, n, w, e; } P[SKY_PLANETS] = {    /* mean longitude, degrees per day, perihelion, eccentricity */
        { 252.251, 4.0923344, 77.458, 0.20564 }, { 181.980, 1.6021302, 131.602, 0.00678 }, { 100.466, 0.9856091, 102.938, 0.01671 },
        { 355.446, 0.5240207, 336.056, 0.09339 }, { 34.397, 0.0830853, 14.728, 0.04839 }, { 49.954, 0.0334442, 92.599, 0.05386 } };
    double l = P[p].l + P[p].n * sky_days(utc), m = fmod(l - P[p].w, 360) * SKY_RAD, e = P[p].e;
    double c = (2 * e - e * e * e / 4) * sin(m) + 1.25 * e * e * sin(2 * m) + 13.0 / 12 * e * e * e * sin(3 * m);
    return sky_wrap(l + c / SKY_RAD);
}
