/* gb_notif.c — see gb_notif.h */
#include "gb_notif.h"
#include "emoji.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* case-insensitive (ASCII) substring */
static bool has(const char *s, const char *w)
{
    size_t n = strlen(w);
    for (; *s; s++) {
        size_t i = 0;
        while (i < n && s[i] && tolower((unsigned char)s[i]) == w[i]) i++;
        if (i == n) return true;
    }
    return false;
}

/* Gadgetbridge sends the displayed app name, not a category */
static uint8_t category(const char *src)
{
    static const struct { const char *w; uint8_t cat; } MAP[] = {
        { "sms", ANCS_CAT_SOCIAL }, { "messag", ANCS_CAT_SOCIAL }, { "bericht", ANCS_CAT_SOCIAL },
        { "messenger", ANCS_CAT_SOCIAL }, { "whatsapp", ANCS_CAT_SOCIAL }, { "signal", ANCS_CAT_SOCIAL },
        { "telegram", ANCS_CAT_SOCIAL }, { "mail", ANCS_CAT_EMAIL }, { "outlook", ANCS_CAT_EMAIL },
        { "calendar", ANCS_CAT_SCHEDULE }, { "agenda", ANCS_CAT_SCHEDULE },
        { "phone", ANCS_CAT_MISSED_CALL }, { "telefoon", ANCS_CAT_MISSED_CALL },
    };
    for (size_t i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) if (has(src, MAP[i].w)) return MAP[i].cat;
    return ANCS_CAT_OTHER;
}

static void put(char *dst, size_t size, const char *src)
{
    snprintf(dst, size, "%s", src);      /* a cut UTF-8 character is cleaned by text_sanitize() */
}

gb_action_t gb_to_notif(const gb_msg_t *m, ancs_notif_t *n)
{
    const char *t = gb_get_str(m, "t", "");
    memset(n, 0, sizeof(*n));

    if (strcmp(t, "notify") == 0) {
        const char *src = gb_get_str(m, "src", "");
        const char *title = gb_get_str(m, "title", "");
        const char *sender = gb_get_str(m, "sender", "");
        const char *subject = gb_get_str(m, "subject", "");
        const char *body = gb_get_str(m, "body", "");
        n->uid = (uint32_t)gb_get_int(m, "id", 0);
        n->category = category(src);
        n->flags = ANCS_FLAG_NEGATIVE;           /* "Clear" also dismisses it on the phone */
        put(n->app_id, sizeof(n->app_id), src);
        put(n->app_name, sizeof(n->app_name), src);
        const char *head = *title ? title : *sender ? sender : subject;
        emoji_from_text(n->title, sizeof(n->title), head);
        if (*subject && subject != head && strcmp(subject, head) != 0 && strcmp(subject, body) != 0)
        {
            size_t k = emoji_from_text(n->message, sizeof(n->message) - 1, subject);
            if (*body) n->message[k++] = '\n';
            emoji_from_text(n->message + k, sizeof(n->message) - k, body);
        } else {
            emoji_from_text(n->message, sizeof(n->message), body);
        }
        return (*n->title || *n->message) ? GB_ACT_ADD : GB_ACT_NONE;
    }
    if (strcmp(t, "notify-") == 0) {
        n->uid = (uint32_t)gb_get_int(m, "id", 0);
        return GB_ACT_REMOVE;
    }
    if (strcmp(t, "call") == 0) {
        n->uid = GB_CALL_UID;
        const char *cmd = gb_get_str(m, "cmd", "");
        if (strcmp(cmd, "incoming") != 0) return GB_ACT_REMOVE;   /* accept, start, end, reject, outgoing */
        const char *name = gb_get_str(m, "name", "");
        n->category = ANCS_CAT_INCOMING_CALL;
        n->flags = ANCS_FLAG_POSITIVE | ANCS_FLAG_NEGATIVE | ANCS_FLAG_IMPORTANT;
        put(n->app_id, sizeof(n->app_id), "call");
        emoji_from_text(n->title, sizeof(n->title), *name ? name : gb_get_str(m, "number", ""));
        return GB_ACT_ADD;
    }
    if (strcmp(t, "find") == 0) {
        n->uid = GB_FIND_UID;
        if (strcmp(gb_get_str(m, "n", ""), "true") != 0) return GB_ACT_REMOVE;
        put(n->app_id, sizeof(n->app_id), "find");
        put(n->app_name, sizeof(n->app_name), "Gadgetbridge");
        put(n->title, sizeof(n->title), "Find my watch");
        return GB_ACT_ADD;
    }
    return GB_ACT_NONE;
}
