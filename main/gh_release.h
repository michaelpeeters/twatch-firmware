/*
 * gh_release.h — names of the project's releases on GitHub: version in the
 * address of the latest release, address of its update file, comparison.
 * Pure calculation, tested on a PC (host_tests/test_release.c).
 */
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define GH_PROJECT "https://github.com/michaelpeeters/twatch-firmware"

/* ".../releases/tag/t-watch-0.33.1-v3.9" -> "0.33.1-v3.9" */
static inline bool gh_version_from_url(const char *url, char *ver, size_t cap)
{
    static const char MARK[] = "/releases/tag/t-watch-";
    const char *p = url ? strstr(url, MARK) : NULL;
    if (!p) return false;
    p += sizeof MARK - 1;
    size_t n = strspn(p, "0123456789.-v");
    if (p[n] || !n || n >= cap || p[0] < '0' || p[0] > '9' || !strstr(p, "-v")) return false;
    memcpy(ver, p, n + 1);
    return true;
}

/* "0.33.1-v3.9" -> "3.9", the part people see */
static inline const char *gh_short(const char *ver)
{
    const char *p = strstr(ver, "-v");
    return p ? p + 2 : ver;
}

static inline bool gh_update_url(const char *ver, bool iphone, char *url, size_t cap)
{
    int n = snprintf(url, cap, GH_PROJECT "/releases/download/t-watch-%s/twatch2020v3-%s%s-update.bin", ver, gh_short(ver),
                     iphone ? "-iphone" : "");
    return n > 0 && (size_t)n < cap;
}

/* number by number: 3.10 is newer than 3.9. > 0 if a is newer */
static inline int gh_version_cmp(const char *a, const char *b)
{
    for (;;) {
        while (*a && (*a < '0' || *a > '9')) a++;
        while (*b && (*b < '0' || *b > '9')) b++;
        if (!*a && !*b) return 0;
        long x = 0, y = 0;
        while (*a >= '0' && *a <= '9' && x < 100000) x = x * 10 + *a++ - '0';
        while (*b >= '0' && *b <= '9' && y < 100000) y = y * 10 + *b++ - '0';
        if (x != y) return x > y ? 1 : -1;
    }
}
