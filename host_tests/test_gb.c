/* Gadgetbridge lines as BangleJSDeviceSupport.java writes them */
#include <assert.h>
#include "gb_steps.h"
#include <stdio.h>
#include <string.h>
#include "gb_notif.h"
#include "emoji.h"
#include "notif_store.h"

int64_t g_fake_time_us;          /* clock of stubs/esp_timer.h */
static gb_msg_t m;
static ancs_notif_t n;
static gb_line_kind_t P(const char *s) { return gb_parse_line(s, strlen(s), &m); }

#define SETTIME(z) "\x10setTime(1798531200);E.setTimeZone(" z ");(s=>s&&(s.timezone=" z \
    ",require('Storage').write('setting.json',s)))(require('Storage').readJSON('setting.json',1))"

int main(void)
{
    assert(P(SETTIME("1.0")) == GB_LINE_SETTIME && m.time == 1798531200 && m.tz_min == 60);
    assert(P(SETTIME("2.0")) == GB_LINE_SETTIME && m.tz_min == 120);
    assert(P(SETTIME("-3.5")) == GB_LINE_SETTIME && m.tz_min == -210);
    assert(P(SETTIME("5.75")) == GB_LINE_SETTIME && m.tz_min == 345);
    assert(P("\x10setTime(1798531200);") == GB_LINE_SETTIME && m.tz_min == INT32_MIN);

    /* accents raw or \x.., euro sign \u20ac, emoji pair, negative id */
    assert(P("\x10GB({\"t\":\"notify\",\"id\":-1234567890,\"src\":\"WhatsApp\",\"title\":\"Ma\\xebl\",\"subject\":\"\","
             "\"body\":\"caf\\xe9 5 \\u20ac \\ud83d\\ude00\\nok\",\"sender\":\"Ma\\xebl\",\"reply\":true,"
             "\"actions\":[{\"title\":\"Mark \\\"read\\\"\"}]})") == GB_LINE_MSG);
    assert(gb_to_notif(&m, &n) == GB_ACT_ADD);
    assert((int32_t)n.uid == -1234567890 && n.category == ANCS_CAT_SOCIAL);
    assert(!strcmp(n.app_name, "WhatsApp") && !strcmp(n.title, "Maël"));
    assert(!strcmp(n.message, "café 5 € \nok"));
    assert(n.flags == ANCS_FLAG_NEGATIVE);

    /* mail: subject and body; base64 form */
    assert(P("\x10GB({\"t\":\"notify\",\"id\":7,\"src\":\"Gmail\",\"title\":\"Jan\",\"subject\":\"Hello\",\"body\":atob(\"6en/\"),\"sender\":\"\"})") == GB_LINE_MSG);
    assert(gb_to_notif(&m, &n) == GB_ACT_ADD && n.category == ANCS_CAT_EMAIL && !strcmp(n.message, "Hello\néé\xc3\xbf"));
    /* empty: nothing to show */
    assert(P("\x10GB({\"t\":\"notify\",\"id\":8,\"src\":\"X\",\"title\":\"\",\"subject\":\"\",\"body\":\"\",\"sender\":\"\"})") == GB_LINE_MSG);
    assert(gb_to_notif(&m, &n) == GB_ACT_NONE);
    assert(P("\x10GB({\"t\":\"notify-\",\"id\":-5})") == GB_LINE_MSG && gb_to_notif(&m, &n) == GB_ACT_REMOVE && (int32_t)n.uid == -5);

    assert(P("\x10GB({\"t\":\"call\",\"cmd\":\"incoming\",\"name\":\"Mama\",\"number\":\"+32470\"})") == GB_LINE_MSG);
    assert(gb_to_notif(&m, &n) == GB_ACT_ADD && n.uid == GB_CALL_UID && n.category == ANCS_CAT_INCOMING_CALL && !strcmp(n.title, "Mama"));
    assert(P("\x10GB({\"t\":\"call\",\"cmd\":\"end\",\"name\":\"\"})") == GB_LINE_MSG && gb_to_notif(&m, &n) == GB_ACT_REMOVE && n.uid == GB_CALL_UID);

    assert(P("\x10GB({\"t\":\"musicinfo\",\"artist\":\"NPO\",\"album\":\"A\",\"track\":\"Afl. 1: \\\"x\\\"\",\"dur\":3600,\"c\":-1,\"n\":-1})") == GB_LINE_MSG);
    assert(gb_get_int(&m, "dur", 0) == 3600 && !strcmp(gb_get(&m, "track"), "Afl. 1: \"x\"") && gb_to_notif(&m, &n) == GB_ACT_NONE);
    assert(P("\x10GB({\"t\":\"audio\",\"v\":53.333})") == GB_LINE_MSG && gb_get_int(&m, "v", -1) == 53);
    assert(P("\x10GB({\"t\":\"find\",\"n\":true})") == GB_LINE_MSG && gb_to_notif(&m, &n) == GB_ACT_ADD);

    /* smileys: names and text faces become one private character each */
    #define E(s) (emoji_from_text(eb, sizeof eb, s), eb)
    char eb[64];
    static const char *const FACE[] = { "O:-)", ":-D", ":'D", "X-D", ";-)", ":-)", ":-p", "B-)", ":-/", ":-S", ";-*", ":-*", ":-P", ";-P", "X-P",
        ":-@", ":'(", ":-(", ":-O", "X-o", "(-:", "<-@", "@->", ":)", ":*", "<3", ":+1:", ":-1:", ":be:", ":100:", ":heart_eyes:" };
    for (size_t i = 0; i < sizeof FACE / sizeof *FACE; i++)
        if (strlen(E(FACE[i])) != 4 || (unsigned char)eb[0] != 0xF3) { printf("smiley %s\n", FACE[i]); assert(0); }
    for (int i = 0; i < emoji_count; i++) {
        assert(!i || strcmp(emoji_tab[i - 1].name, emoji_tab[i].name) <= 0);
        char t[80];
        snprintf(t, sizeof t, ":%s:", emoji_tab[i].name);
        assert(strlen(E(t)) == 4);
    }
    assert(strlen(E("ok:joy::joy:!")) == 11);
    static const char *const KEEP[] = { "12:30:45", "aa:be:12:cd", "http://x.be:8080/a", "Let op:* a", "5<30", "x -> y", ":nope:", "10:100:5", ":", "" };
    for (size_t i = 0; i < sizeof KEEP / sizeof *KEEP; i++) assert(!strcmp(E(KEEP[i]), KEEP[i]));
    for (size_t k = 1; k < 12; k++) { char s[12]; assert(emoji_from_text(s, k, "a:joy::joy:") < k && strlen(s) < k); }
    assert(P("\x10GB({\"t\":\"notify\",\"id\":10,\"src\":\"X\",\"title\":\"A :tada:\",\"body\":\"caf\\xe9 :-D\"})") == GB_LINE_MSG);
    assert(gb_to_notif(&m, &n) == GB_ACT_ADD);
    text_sanitize(n.title); text_sanitize(n.message);
    assert(strlen(n.title) == 6 && strlen(n.message) == 10);

    /* longest body, all 3-byte characters: must not overflow */
    static char big[4096];
    strcpy(big, "\x10GB({\"t\":\"notify\",\"id\":9,\"src\":\"X\",\"title\":\"T\",\"body\":\"");
    for (int i = 0; i < 400; i++) strcat(big, "\\u20ac");
    strcat(big, "\",\"sender\":\"S\"})");
    assert(P(big) == GB_LINE_MSG && gb_to_notif(&m, &n) == GB_ACT_ADD && !strcmp(gb_get(&m, "sender"), "S"));
    bool alert;
    notif_entry_t *e = ns_add(&n, &alert);
    assert(alert && strlen(e->n.message) <= ANCS_MSG_MAX && strlen(e->n.message) % 3 == 0);
    assert(ns_remove_uid(9));

    /* malformed or truncated at every length: no crash */
    for (size_t k = 0; k < strlen(big); k++) gb_parse_line(big, k, &m);
    unsigned r = 1;
    char junk[200];
    for (int i = 0; i < 200000; i++) {
        int l = 0;
        memcpy(junk, "\x10GB({", 5); l = 5;
        static const char A[] = "{}[]()\"'\\,:atob0123456789uxGBt \xe9";
        while (l < 60) { r = r * 1103515245u + 12345u; junk[l++] = A[(r >> 16) % (sizeof(A) - 1)]; }
        if (gb_parse_line(junk, l, &m) == GB_LINE_MSG) gb_to_notif(&m, &n);
    }
    gb_steps_t st = GB_STEPS_INIT;
    uint32_t hist[7] = { 0 }, out[8];
    assert(gb_steps_delta(&st, 100, 500, hist, 7, out) == 0);                     /* before the first call: not sent */
    assert(gb_steps_delta(&st, 100, 620, hist, 7, out) == 1 && out[0] == 120);
    assert(gb_steps_delta(&st, 100, 620, hist, 7, out) == 1 && out[0] == 0);
    hist[0] = 900;                                                                /* midnight */
    assert(gb_steps_delta(&st, 101, 30, hist, 7, out) == 2 && out[0] == 30 && out[1] == 280);
    hist[0] = 2000; hist[1] = 1000; hist[2] = 230;                                /* 3 days away */
    assert(gb_steps_delta(&st, 104, 5, hist, 7, out) == 4 && out[0] == 5 && out[1] == 2000 && out[2] == 1000 && out[3] == 200);
    assert(gb_steps_delta(&st, 120, 7, hist, 7, out) == 8 && out[7] == 0);        /* longer than the history */
    puts("Gadgetbridge : OK");
    return 0;
}
