/* Release names on GitHub: only a real version is accepted, and 3.10 is newer than 3.9. */
#include <assert.h>
#include "gh_release.h"

int main(void)
{
    char v[32], u[200];
    assert(gh_version_from_url("https://github.com/michaelpeeters/twatch-firmware/releases/tag/t-watch-0.33.1-v3.8", v, sizeof v));
    assert(!strcmp(v, "0.33.1-v3.8") && !strcmp(gh_short(v), "3.8"));
    assert(gh_update_url(v, false, u, sizeof u));
    assert(!strcmp(u, "https://github.com/michaelpeeters/twatch-firmware/releases/download/t-watch-0.33.1-v3.8/twatch2020v3-3.8-update.bin"));
    assert(!gh_update_url(v, false, u, 40));
    assert(gh_update_url(v, true, u, sizeof u) && strstr(u, "/twatch2020v3-3.8-iphone-update.bin"));
    assert(!gh_version_from_url(NULL, v, sizeof v));
    assert(!gh_version_from_url("https://github.com/michaelpeeters/twatch-firmware/releases", v, sizeof v));
    assert(!gh_version_from_url("https://x/releases/tag/t-watch-", v, sizeof v));
    assert(!gh_version_from_url("https://x/releases/tag/v0.33.1", v, sizeof v));
    assert(!gh_version_from_url("https://x/releases/tag/t-watch-0.33.1", v, sizeof v));
    assert(!gh_version_from_url("https://x/releases/tag/t-watch-0.33.1-v3.8/../../x", v, sizeof v));
    assert(!gh_version_from_url("https://x/releases/tag/t-watch-0.33.1-v3.8888888888888888888888888", v, sizeof v));
    assert(gh_version_cmp("0.33.1-v3.10", "0.33.1-v3.9") > 0);
    assert(gh_version_cmp("0.33.1-v3.8", "0.33.1-v3.9") < 0);
    assert(gh_version_cmp("0.33.1-v3.9", "0.33.1-v3.9") == 0);
    assert(gh_version_cmp("0.34.0-v3.9", "0.33.1-v3.10") > 0);
    assert(gh_version_cmp("0.33.1-v4", "0.33.1-v3.9") > 0);
    puts("Release: OK");
    return 0;
}
