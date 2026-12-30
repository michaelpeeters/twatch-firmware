/* daylight.h — how much daylight there is outside, from the date and time (header
 * only, tested on the PC). The watch has no light sensor. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "alarm_calc.h"

/* Brussels; a few hundred km only shifts sunrise by minutes */
#define DAYLIGHT_LAT 50.85
#define DAYLIGHT_LON 4.35

/* A place stored from the phone's GPS (Settings > Display), in tenths of a degree: about 10 km is plenty for the sun */
#define PLACE_NONE INT16_MIN
typedef struct { int16_t lat10, lon10, zone; } place_t;       /* zone = minutes from Belgian time where it was stored */
static inline int place_zone(time_t utc, int tz_offset_min) { return tz_offset_min - eu_offset_min(utc); }

/* Where the watch is. The phone always tells the time zone, never the place. The stored place counts as long as the time zone
 * fits it (90 minutes: summer time does not start everywhere at once). Otherwise Brussels, moved along with the time zone:
 * 15 degrees per hour, so within an hour or so, and the latitude stays that of Brussels. */
static inline void place_now(const place_t *p, time_t utc, int tz_offset_min, double *lat, double *lon)
{
    int zone = place_zone(utc, tz_offset_min);
    if (p->lat10 != PLACE_NONE && abs(zone - p->zone) <= 90) { *lat = p->lat10 / 10.0; *lon = p->lon10 / 10.0; return; }
    *lat = DAYLIGHT_LAT;
    *lon = DAYLIGHT_LON + zone / 4.0;
}

/* "lat" and "lon" as sent by the phone; false if they are not a place (missing, out of range, 0/0) */
static inline bool place_parse(const char *lat, const char *lon, place_t *p)
{
    if (!lat || !lon) return false;
    char *e1, *e2;
    double a = strtod(lat, &e1), o = strtod(lon, &e2);
    if (e1 == lat || e2 == lon || !(fabs(a) <= 90) || !(fabs(o) <= 180) || (a == 0 && o == 0)) return false;
    p->lat10 = (int16_t)lround(a * 10);
    p->lon10 = (int16_t)lround(o * 10);
    return true;
}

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
