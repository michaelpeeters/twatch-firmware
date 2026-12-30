/* Power saving: one question per discharge */
#include <assert.h>
#include <stdio.h>
#include "saver.h"

int main(void)
{
    saver_t s = { 0 };
    int n = 0;
    for (int p = 100; p > 0; p--) n += saver_ask(&s, p, false, false);
    assert(n == 1);
    assert(!saver_ask(&s, 14, false, false));            /* asked already */
    assert(!saver_ask(&s, 14, true, false));             /* charger: ready for the next time */
    assert(saver_ask(&s, 14, false, false));
    s.asked = false;
    assert(!saver_ask(&s, 0, false, false));
    assert(!saver_ask(&s, 10, false, true));             /* quiet mode already saves */
    assert(saver_ask(&s, 10, false, false));             /* quiet mode over, still low */
    assert(!saver_ask(&s, 17, false, false) && !saver_ask(&s, 14, false, false));   /* wobbling value */
    puts("Saver: OK");
    return 0;
}
