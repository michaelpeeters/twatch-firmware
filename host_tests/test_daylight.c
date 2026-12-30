/* Auto brightness: sun position against published sunrise/sunset times in Brussels */
#include <assert.h>
#include <stdio.h>
#include "daylight.h"
#define D(t) daylight_now(t, DAYLIGHT_LAT, DAYLIGHT_LON)
int main(void)
{
    const time_t dec29 = 1798502400, jun21 = 1782000000;             /* 00:00 UTC, 2026 */
    /* sun on the horizon (value 0.5; refraction makes the published time a few minutes earlier/later) */
    #define NEAR(t) do { float a = D((t) - 900), b = D((t) + 900); assert((a - .5f) * (b - .5f) < 0); } while (0)
    NEAR(dec29 + 7 * 3600 + 50 * 60);     /* sunrise 08:45 local */
    NEAR(dec29 + 15 * 3600 + 40 * 60);    /* sunset 16:44 local */
    NEAR(jun21 + 3 * 3600 + 35 * 60);     /* sunrise 05:29 local */
    NEAR(jun21 + 19 * 3600 + 55 * 60);    /* sunset 22:00 local */
    assert(D(dec29) == 0 && D(dec29 + 12 * 3600) == 1 && D(jun21 + 12 * 3600) == 1);
    assert(daylight_level(10, 0) == 10 && daylight_level(10, 1) == 96 && daylight_level(255, 1) == 255);
    double la, lo;
    place_t none = { PLACE_NONE, 0, 0 }, p = { 0, 0, 0 };
    #define AT(pl, t, tz, A, O) do { place_now(pl, t, tz, &la, &lo); assert(fabs(la - (A)) < 1e-6 && fabs(lo - (O)) < 1e-6); } while (0)
    AT(&none, 1798632000, 60, DAYLIGHT_LAT, DAYLIGHT_LON);          /* winter and summer at home */
    AT(&none, 1782013200, 120, DAYLIGHT_LAT, DAYLIGHT_LON);
    AT(&none, 1798632000, -300, DAYLIGHT_LAT, -85.65);              /* New York: 6 hours west */
    assert(place_parse("40.7128", "-74.0060", &p) && p.lat10 == 407 && p.lon10 == -740);
    p.zone = place_zone(1798632000, -300);
    AT(&p, 1798632000, -300, 40.7, -74.0);
    AT(&p, 1782013200, -240, 40.7, -74.0);                          /* summer there too */
    AT(&p, 1798632000, 60, DAYLIGHT_LAT, DAYLIGHT_LON);             /* flown home: not New York any more */
    assert(!place_parse("0.0", "0.0", &p) && !place_parse(NULL, "4", &p) && !place_parse("x", "4", &p) && !place_parse("91", "4", &p)
           && !place_parse("nan", "4", &p));
    puts("Daylight: OK");
    return 0;
}
