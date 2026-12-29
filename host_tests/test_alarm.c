/* Alarm arithmetic, phone alarm list, change to summer time */
#include <assert.h>
#include <stdio.h>
#include "alarm_calc.h"

static int64_t at(int y, int mo, int d, int h, int mi)
{ struct tm t = { .tm_year = y - 1900, .tm_mon = mo - 1, .tm_mday = d, .tm_hour = h, .tm_min = mi }; return timegm(&t); }

int main(void)
{
    int w = -1;
    alarm_t a[3] = { { 6, 30, ALARM_WEEKDAYS, 1, 0 }, { 5, 0, ALARM_ONCE, 0, 0 }, { 8, 0, 64, 1, 0 } };
    assert(alarm_weekday(at(2026, 12, 29, 12, 0)) == 1);                           /* Tuesday */
    assert(alarm_next(a, 3, at(2026, 12, 29, 6, 29), &w) == at(2026, 12, 29, 6, 30) && w == 0);
    assert(alarm_next(a, 3, at(2026, 12, 29, 6, 30), &w) == at(2026, 12, 30, 6, 30));   /* strictly after */
    assert(alarm_next(a, 3, at(2027, 1, 1, 7, 0), &w) == at(2027, 1, 3, 8, 0) && w == 2);  /* Friday -> Sunday */
    assert(alarm_next(a + 2, 1, at(2027, 1, 3, 8, 0), &w) == at(2027, 1, 10, 8, 0));
    a[0].on = a[2].on = 0;
    assert(alarm_next(a, 3, at(2026, 12, 29, 6, 0), &w) == 0);
    a[1].on = 1;
    assert(alarm_next(a, 3, at(2026, 12, 31, 23, 0), &w) == at(2027, 1, 1, 5, 0) && w == 1);

    alarm_t p[10];
    #define P(s) alarm_parse(s, sizeof(s) - 1, p, 10)
    assert(P("\x10GB({\"t\":\"alarm\",\"d\":[{\"h\":6,\"m\":5,\"rep\":31,\"on\":true},{\"h\":23,\"m\":59,\"rep\":0,\"on\":false},{\"h\":7,\"m\":0,\"rep\":127}]})") == 3);
    assert(p[0].h == 6 && p[0].m == 5 && p[0].rep == 31 && p[0].on && !p[1].on && p[1].h == 23 && p[2].on && p[2].rep == 127);
    assert(P("GB({\"t\":\"alarm\",\"d\":[]})") == 0);
    assert(P("GB({\"t\":\"notify\",\"title\":\"alarm\"})") == -1);
    assert(P("GB({\"t\":\"alarm\",\"d\":[{\"h\":99,\"m\":5}]})") == 0);
    assert(P("GB({\"t\":\"alarm\",\"d\":[{\"h\":6") == 0);
    alarm_t old[1] = { { 6, 5, 0, 0, 1 } }, f[2] = { { 6, 5, 0, 1, 0 }, { 6, 5, 31, 1, 0 } };
    alarm_merge(f, 2, old, 1);
    assert(!f[0].on && f[0].rang && f[1].on);
    /* own and phone alarm at the same time: both one-time ones are done, a daily one stays */
    alarm_t g[4] = { { 6, 30, 0, 1, 0 }, { 6, 30, 0, 1, 0 }, { 6, 30, 127, 1, 0 }, { 6, 35, 0, 1, 0 } };
    assert(alarm_done(g, 4, 1) && !g[0].on && !g[1].on && g[0].rang && g[2].on && g[3].on);
    assert(!alarm_done(g, 4, 2) && g[2].on);

    /* 2027: 28 March and 31 October; 2026: 29 March and 25 October */
    assert(eu_offset_min(at(2027, 3, 28, 0, 59)) == 60 && eu_offset_min(at(2027, 3, 28, 1, 0)) == 120);
    assert(eu_offset_min(at(2027, 10, 31, 0, 59)) == 120 && eu_offset_min(at(2027, 10, 31, 1, 0)) == 60);
    assert(eu_offset_min(at(2026, 3, 29, 0, 59)) == 60 && eu_offset_min(at(2026, 3, 29, 1, 0)) == 120);
    assert(eu_offset_min(at(2026, 10, 25, 0, 59)) == 120 && eu_offset_min(at(2026, 10, 25, 1, 0)) == 60);
    assert(eu_offset_min(at(2026, 3, 1, 12, 0)) == 60 && eu_offset_min(at(2026, 3, 31, 12, 0)) == 120);
    assert(eu_offset_min(at(2026, 10, 1, 12, 0)) == 120 && eu_offset_min(at(2026, 10, 31, 12, 0)) == 60);
    assert(eu_offset_min(at(2026, 7, 1, 0, 0)) == 120 && eu_offset_min(at(2026, 12, 29, 0, 0)) == 60);
    puts("Alarm: OK");
    return 0;
}
