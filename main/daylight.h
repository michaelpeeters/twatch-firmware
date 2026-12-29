/* daylight.h — how much daylight there is outside, from the date and time (header
 * only, tested on the PC). The watch has no light sensor. */
#pragma once
#include <math.h>
#include <time.h>

/* Brussels; a few hundred km only shifts sunrise by minutes */
#define DAYLIGHT_LAT 50.85
#define DAYLIGHT_LON 4.35

/* 0 = night, 1 = day, gradual while the sun is between 6 degrees below and above the horizon */
static inline float daylight_now(time_t utc, double lat, double lon)
{
    const double rad = 3.14159265358979 / 180;
    double d = (double)utc / 86400.0 - 10957.5;                      /* days since J2000 */
    double g = fmod(357.529 + 0.98560028 * d, 360.0) * rad;
    double l = (fmod(280.459 + 0.98564736 * d, 360.0) + 1.915 * sin(g) + 0.020 * sin(2 * g)) * rad;
    double e = 23.439 * rad, dec = asin(sin(e) * sin(l)), ra = atan2(cos(e) * sin(l), cos(l));
    double h = fmod(18.697374558 + 24.06570982441908 * d, 24.0) * 15 * rad + lon * rad - ra;
    double alt = asin(sin(lat * rad) * sin(dec) + cos(lat * rad) * cos(dec) * cos(h)) / rad;
    double k = (alt + 6) / 12;
    return (float)(k < 0 ? 0 : k > 1 ? 1 : k);
}

/* Auto brightness: the level set by the user at night, a third of the way to the maximum by day */
static inline int daylight_level(int level, float day) { return level + (int)((255 - level) * 0.35f * day + 0.5f); }
