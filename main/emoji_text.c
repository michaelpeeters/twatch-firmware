/* emoji_text.c — see emoji.h (pure C, tested on the PC) */
#include "emoji.h"
#include <ctype.h>
#include <stdbool.h>
#include <string.h>

static int find(const char *s, size_t n)
{
    int lo = 0, hi = emoji_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, c = strncmp(s, emoji_tab[mid].name, n);
        if (!c && emoji_tab[mid].name[n]) c = -1;
        if (!c) return mid;
        if (c < 0) hi = mid - 1; else lo = mid + 1;
    }
    return -1;
}

/* From EmojiConverter.java in Gadgetbridge; longer ones first. The arrows stay text.
 * rule: 1 = not straight after a letter or digit; 2 = not between letters or digits */
static const struct { const char *t, *name; int rule; } SMILEY[] = {
    { "O:-)", "innocent", 1 },
    { ":-D", "grinning", 0 }, { ":'D", "joy", 0 }, { "X-D", "laughing", 1 }, { ";-)", "wink", 0 }, { ":-)", "blush", 0 },
    { ":-p", "yum", 0 }, { "B-)", "sunglasses", 1 }, { ":-/", "confused", 0 }, { ":-S", "disappointed", 0 },
    { ";-*", "kissing_heart", 0 }, { ":-*", "kissing_closed_eyes", 0 }, { ":-P", "stuck_out_tongue", 0 },
    { ";-P", "stuck_out_tongue_winking_eye", 0 }, { "X-P", "stuck_out_tongue_closed_eyes", 1 }, { ":-@", "angry", 0 },
    { ":'(", "cry", 0 }, { ":-(", "persevere", 0 }, { ":-O", "open_mouth", 0 }, { "X-o", "astonished", 1 },
    { "(-:", "upside_down", 0 }, { "<-@", "point_left", 0 }, { "@->", "point_right", 0 },
    { ":)", "slightly_smiling", 0 }, { ":*", "kissing", 1 }, { "<3", "heart", 2 },
};

/* a smiley starts at s: its number, and *len = bytes of text it replaces */
static int match(const char *s, bool after_word, size_t *len)
{
    if (*s == ':') {
        size_t n = 1;
        while (s[n] && s[n] != ':' && s[n] != ' ' && s[n] != '\n' && n < 64) n++;
        /* short names are flags (":be:"), but also pieces of a time or an address: 12:be:30 */
        if (s[n] == ':' && n > 1 && (n > 4 || !isalnum((unsigned char)s[n + 1]))) {
            *len = n + 1;
            int i = find(s + 1, n - 1);
            if (i >= 0) return i;
        }
    }
    if (!strchr(":;OXB(<@", *s)) return -1;
    for (size_t i = 0; i < sizeof(SMILEY) / sizeof(SMILEY[0]); i++) {
        size_t n = strlen(SMILEY[i].t);
        if (strncmp(s, SMILEY[i].t, n)) continue;
        if (SMILEY[i].rule == 1 && after_word) continue;
        if (SMILEY[i].rule == 2 && isalnum((unsigned char)s[n])) continue;
        *len = n;
        return find(SMILEY[i].name, strlen(SMILEY[i].name));
    }
    return -1;
}

size_t emoji_from_text(char *dst, size_t size, const char *src)
{
    size_t o = 0;
    bool word = false;                       /* the character before was a letter or a digit */
    if (!size) return 0;
    while (*src && o + 1 < size) {
        size_t len = 0;
        int i = match(src, word, &len);
        if (i >= 0) {
            if (o + 4 >= size) break;
            uint32_t cp = EMOJI_CP + (uint32_t)i;
            dst[o++] = (char)(0xF0 | cp >> 18);
            dst[o++] = (char)(0x80 | (cp >> 12 & 0x3F));
            dst[o++] = (char)(0x80 | (cp >> 6 & 0x3F));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
            src += len;
            word = false;
        } else {
            word = isalnum((unsigned char)*src) || (*src & 0x80);
            dst[o++] = *src++;
        }
    }
    dst[o] = 0;
    return o;
}
