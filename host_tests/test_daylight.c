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
    puts("Daylight: OK");
    return 0;
}
