/* face_retro.c — see face_retro.h */
#include "face_retro.h"
#include <stdio.h>
#include <string.h>
#include "alarm.h"
#include "fonts/fonts.h"
#include "i18n.h"

#define F24 (&font_lcars_24)           /* condensed capitals, digits and icons */
#define WALK "\xEF\x95\x94"

enum { T_TIME, T_TIME2, T_DAY, T_DATE, T_STEPS, T_BATT, T_NOTIF, T_LINK, T_ALARM, T_N };

static retro_t s_kind;
static lv_obj_t *s_root, *s_t[T_N];
static int s_min = -1, s_day = -1, s_pct = -1, s_notifs = -1;
static long s_steps = -2;
static bool s_chg, s_link;
static const lv_area_t *s_o;
static lv_layer_t *s_l;

/* ------------------------------------------------------------------ */
/* Drawing                                                              */
/* ------------------------------------------------------------------ */
static void box(int x, int y, int w, int h, int r, uint32_t c)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = r;
    d.bg_color = lv_color_hex(c);
    lv_area_t a = { s_o->x1 + x, s_o->y1 + y, s_o->x1 + x + w - 1, s_o->y1 + y + h - 1 };
    lv_draw_rect(s_l, &d, &a);
}

static void draw_lcd(void)
{
    box(4, 4, 232, 232, 20, 0x3A3D44);
    box(7, 7, 226, 226, 18, 0x1C1E22);
    box(13, 38, 214, 160, 12, 0x5B6153);
    box(16, 41, 208, 154, 10, 0xA3AD96);
    box(22, 156, 196, 2, 0, 0x7E8872);
}

static void draw_teletext(void)
{
    static const uint32_t C[4] = { 0xB84F4B, 0x5F9F5F, 0xBFAF50, 0x54A3AA };
    box(0, 26, 240, 86, 0, 0x2F4389);
    for (int i = 0; i < 4; i++) box(i * 60, 218, 60, 22, 0, C[i]);
}

static void draw_radio(void)
{
    box(0, 0, 240, 240, 0, 0x4A2F1F);
    for (int y = 3; y < 240; y += 7) box(0, y, 240, 2, 0, y % 3 ? 0x54382A : 0x402617);
    box(8, 38, 224, 128, 10, 0x1F1512);
    box(12, 42, 216, 120, 7, 0x100404);
    box(8, 176, 224, 56, 6, 0xC4B692);
    for (int i = 0; i < 21; i++) box(29 + i * 9, i % 4 ? 212 : 206, 2, i % 4 ? 10 : 16, 0, 0x4A3E2A);
    /* the needle moves along the dial with the steps: right end = 10,000 */
    long s = s_steps < 0 ? 0 : s_steps > 10000 ? 10000 : s_steps;
    box(28 + (int)(s * 180 / 10000), 179, 4, 50, 1, 0xB0382C);
}

static void sprite(int x, int y, uint32_t c)
{
    static const uint16_t INV[8] = { 0x104, 0x088, 0x1FC, 0x376, 0x7FF, 0x5FD, 0x505, 0x0D8 };
    for (int r = 0; r < 8; r++)
        for (int b = 0; b < 11;) {
            if (!(INV[r] >> (10 - b) & 1)) { b++; continue; }
            int e = b;
            while (e < 11 && (INV[r] >> (10 - e) & 1)) e++;
            box(x + b * 2, y + r * 2, (e - b) * 2, 2, 0, c);
            b = e;
        }
}

static void draw_arcade(void)
{
    /* one invader lights up per message */
    for (int i = 0; i < 12; i++)
        sprite(16 + i % 6 * 37, 44 + i / 6 * 25, i < s_notifs ? 0xD29A45 : i < 6 ? 0x66497A : 0x3E6478);
    /* four shields = battery */
    for (int i = 0; i < 4; i++) {
        uint32_t c = s_pct > i * 25 ? (s_pct <= 15 && !s_chg ? 0xB8392C : 0x64965A) : 0x23301F;
        box(20 + i * 57, 164, 28, 18, 3, c);
        box(29 + i * 57, 175, 10, 7, 0, 0x000000);
    }
    box(108, 198, 24, 7, 0, s_link ? 0x7FB77E : 0x44584A);
    box(117, 192, 6, 7, 0, s_link ? 0x7FB77E : 0x44584A);
    box(0, 210, 240, 2, 0, 0x64965A);
}

static void draw_flip(void)
{
    box(0, 0, 240, 240, 0, 0xA85B30);
    box(6, 34, 228, 168, 16, 0x2A2522);
    for (int i = 0; i < 2; i++) box(14 + i * 108, 48, 104, 140, 8, 0x171514);
}

static void draw_flip_top(void)                  /* the hinge crosses the digits */
{
    box(14, 117, 212, 3, 0, 0x2A2522);
    for (int i = 0; i < 2; i++) {
        box(10 + i * 108, 108, 5, 20, 1, 0x6B625A);
        box(116 + i * 108 - 1, 108, 5, 20, 1, 0x6B625A);
    }
}

static void draw_computer(void)
{
    box(0, 0, 240, 240, 0, 0x6F6AA8);
    box(12, 14, 216, 212, 0, 0x37327A);
}

static void draw_cb(lv_event_t *ev)
{
    static void (*const DRAW[RETRO_N])(void) = { draw_lcd, draw_teletext, draw_radio, draw_arcade, draw_flip, draw_computer };
    lv_area_t o;
    lv_obj_get_coords(s_root, &o);
    s_o = &o;
    s_l = lv_event_get_layer(ev);
    if (lv_event_get_code(ev) == LV_EVENT_DRAW_MAIN) DRAW[s_kind]();
    else if (s_kind == RETRO_FLIP) draw_flip_top();
}

/* ------------------------------------------------------------------ */
/* Labels                                                               */
/* ------------------------------------------------------------------ */
static lv_obj_t *text(const lv_font_t *f, uint32_t c, lv_align_t al, int x, int y, const char *s)
{
    lv_obj_t *l = lv_label_create(s_root);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(c), 0);
    lv_label_set_text(l, s);
    lv_obj_align(l, al, x, y);
    lv_obj_add_flag(l, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return l;
}

#define TL LV_ALIGN_TOP_LEFT
#define TR LV_ALIGN_TOP_RIGHT
#define TM LV_ALIGN_TOP_MID

static void build_lcd(void)
{
    const uint32_t ghost = 0x98A28B, ink = 0x23281F;
    text(&font_small_14, 0xA8ADB5, TM, 0, 16, "ALARM  CHRONOGRAPH");
    text(&font_seg_26, ghost, TL, 26, 51, "~~");
    text(&font_seg_26, ghost, TR, -26, 51, "88");
    text(&font_seg_54, ghost, TM, 0, 90, "88:88");
    s_t[T_DAY]   = text(&font_seg_26, ink, TL, 26, 51, "");
    s_t[T_DATE]  = text(&font_seg_26, ink, TR, -26, 51, "");
    s_t[T_LINK]  = text(F24, ink, TL, 88, 46, "");
    s_t[T_NOTIF] = text(F24, ink, TL, 112, 46, "");
    s_t[T_TIME]  = text(&font_seg_54, ink, TM, 0, 90, "");
    s_t[T_STEPS] = text(F24, ink, TL, 26, 161, "");
    s_t[T_BATT]  = text(F24, ink, TR, -26, 161, "");
    text(&font_small_14, 0x9A7B50, TM, 0, 207, "WATER RESIST? NOT REALLY");
}

static void build_teletext(void)
{
    static const char *const FAST[4] = { "Info", "Sport", "TV", N_("Météo") };
    static const struct { const char *t; uint32_t c; int id; } ROW[4] = {
        { N_("Pas"), 0x79B879, T_STEPS }, { N_("Batterie"), 0x6CB9BF, T_BATT },
        { N_("Messages"), 0xB780B7, T_NOTIF }, { N_("Téléphone"), 0xD8D8D8, T_LINK } };
    const lv_font_t *f = &font_ttx_24;
    text(f, 0xD8D8D8, TL, 4, 0, "P100");
    text(f, 0xCDBE5C, TL, 52, 0, "TEXT");
    s_t[T_DATE] = text(f, 0xD8D8D8, TR, -4, 0, "");
    s_t[T_TIME] = text(&font_ttx_110, 0xCDBE5C, TM, 0, 34, "");
    for (int i = 0; i < 4; i++) {
        const char *n = _(ROW[i].t);
        int y = 113 + i * 25, cols = 0, k = 0;
        for (const char *p = n; *p; p++) cols += (*p & 0xC0) != 0x80;
        char dots[24];
        while (k < 12 - cols && k < 23) dots[k++] = '.';
        dots[k] = 0;
        text(f, ROW[i].c, TL, 6, y, n);
        text(f, 0x55585E, TL, 6 + (cols + 1) * 10, y, dots);
        s_t[ROW[i].id] = text(f, 0xD8D8D8, TR, -6, y, "");
    }
    for (int i = 0; i < 4; i++) text(f, 0x000000, TM, i * 60 - 90, 214, _(FAST[i]));
}

static void build_radio(void)
{
    static const char *const MHZ[6] = { "88", "92", "96", "100", "104", "108" };
    const uint32_t lit = 0xCF3A2E, low = 0x9C352C;
    s_t[T_STEPS] = text(F24, 0xC9B48F, TL, 12, 4, "");
    s_t[T_DATE]  = text(F24, 0xC9B48F, TR, -12, 4, "");
    text(&font_seg_54, 0x260A08, TM, 0, 56, "88:88");
    s_t[T_TIME]  = text(&font_seg_54, lit, TM, 0, 56, "");
    s_t[T_ALARM] = text(F24, low, TL, 22, 126, "");
    s_t[T_NOTIF] = text(F24, low, TM, 14, 126, "");
    s_t[T_BATT]  = text(F24, low, TR, -22, 126, "");
    for (int i = 0; i < 6; i++) text(&font_text_16, 0x3A3020, TM, i * 36 - 90, 183, MHZ[i]);
}

static void build_arcade(void)
{
    const lv_font_t *f = &font_pixel_16;
    s_t[T_STEPS] = text(f, 0x7FB77E, TL, 8, 12, "");
    s_t[T_DATE]  = text(f, 0xD8D8D8, TR, -8, 12, "");
    s_t[T_TIME]  = text(&font_pixel_40, 0xE0E0E0, TM, 3, 110, "");
    s_t[T_BATT]  = text(f, 0xD8D8D8, TL, 8, 219, "");
    s_t[T_NOTIF] = text(f, 0xD29A45, TR, -8, 219, "");
}

static void build_flip(void)
{
    const uint32_t c = 0x24160D;
    s_t[T_DATE]  = text(F24, c, TL, 12, 1, "");
    s_t[T_BATT]  = text(F24, c, TR, -12, 1, "");
    s_t[T_TIME]  = text(&font_flip_116, 0xE4DCCB, TM, -54, 77, "");
    s_t[T_TIME2] = text(&font_flip_116, 0xE4DCCB, TM, 54, 77, "");
    s_t[T_STEPS] = text(F24, c, TL, 12, 205, "");
    s_t[T_NOTIF] = text(F24, c, TR, -12, 205, "");
}

static void build_computer(void)
{
    const lv_font_t *f = &font_pixel_16;
    const uint32_t c = 0xA5A1D6;
    text(f, c, TL, 18, 24, "READY.");
    text(f, c, TL, 18, 46, "PRINT TIME$");
    s_t[T_TIME]  = text(&font_pixel_40, 0xD9D7F2, TM, 3, 80, "");
    s_t[T_DATE]  = text(f, c, TL, 18, 136, "");
    s_t[T_STEPS] = text(f, c, TL, 18, 158, "");
    s_t[T_BATT]  = text(f, c, TL, 18, 180, "");
    s_t[T_NOTIF] = text(f, c, TL, 18, 202, "");
}

lv_obj_t *face_retro_create(lv_obj_t *parent, retro_t kind)
{
    static void (*const BUILD[RETRO_N])(void) = { build_lcd, build_teletext, build_radio, build_arcade, build_flip, build_computer };
    s_kind = kind < RETRO_N ? kind : RETRO_LCD;
    s_min = s_day = s_pct = s_notifs = -1;
    s_steps = -2;
    memset(s_t, 0, sizeof s_t);
    s_root = lv_obj_create(parent);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, 240, 240);
    lv_obj_set_style_bg_color(s_root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_root, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(s_root, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_root, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(s_root, draw_cb, LV_EVENT_DRAW_POST, NULL);
    BUILD[s_kind]();
    return s_root;
}

/* ------------------------------------------------------------------ */
/* Values                                                               */
/* ------------------------------------------------------------------ */
static void put(int id, const char *s)
{
    if (s_t[id] && strcmp(lv_label_get_text(s_t[id]), s)) lv_label_set_text(s_t[id], s);
}

/* "févr." -> "FÉVR", at most max characters */
static void caps(char *d, size_t n, const char *s, int max)
{
    size_t k = 0;
    for (; *s && k + 2 < n; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '.') continue;
        if ((c & 0xC0) != 0x80 && max-- == 0) break;
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (k && (unsigned char)d[k - 1] == 0xC3 && c >= 0xA0 && c <= 0xBE) c -= 32;
        d[k++] = (char)c;
    }
    d[k] = 0;
}

static void show_alarm(void)
{
    char a[24], b[32];
    if (!s_t[T_ALARM]) return;
    alarm_text(a, sizeof a);
    const char *t = strchr(a, ' ');              /* "Tue 06:30": the time is enough */
    snprintf(b, sizeof b, "%s", t ? t + 1 : "");
    put(T_ALARM, b);
}

void face_retro_set_time(const struct tm *tm, bool force)
{
    static const char *const JOURS[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    static const char *const MOIS[] = { N_("janv."), N_("févr."), N_("mars"), N_("avr."), N_("mai"), N_("juin"),
                                        N_("juil."), N_("août"), N_("sept."), N_("oct."), N_("nov."), N_("déc.") };
    char b[48];
    if (force || tm->tm_min != s_min) {
        s_min = tm->tm_min;
        if (s_t[T_TIME2]) {
            snprintf(b, sizeof b, "%02d", tm->tm_hour);
            put(T_TIME, b);
            snprintf(b, sizeof b, "%02d", tm->tm_min);
            put(T_TIME2, b);
        } else {
            snprintf(b, sizeof b, "%02d:%02d", tm->tm_hour, tm->tm_min);
            put(T_TIME, b);
        }
        show_alarm();
    }
    if (force || tm->tm_yday != s_day) {
        char j[16], m[16];
        s_day = tm->tm_yday;
        caps(j, sizeof j, _(JOURS[tm->tm_wday % 7]), s_kind == RETRO_LCD ? 2 : 3);
        caps(m, sizeof m, _(MOIS[tm->tm_mon % 12]), 4);
        put(T_DAY, j);
        if (s_kind == RETRO_LCD) snprintf(b, sizeof b, "%d", tm->tm_mday);
        else if (s_kind == RETRO_ARCADE) snprintf(b, sizeof b, "%s %d", j, tm->tm_mday);
        else snprintf(b, sizeof b, "%s %d %s", j, tm->tm_mday, m);
        put(T_DATE, b);
    }
}

void face_retro_set_status(int pct, bool charging, bool linked, int notifs)
{
    show_alarm();
    if (pct == s_pct && charging == s_chg && linked == s_link && notifs == s_notifs) return;
    s_pct = pct; s_chg = charging; s_link = linked; s_notifs = notifs;
    char b[48];
    bool plain = s_kind == RETRO_ARCADE || s_kind == RETRO_COMPUTER || s_kind == RETRO_TELETEXT;     /* fonts without icons */
    snprintf(b, sizeof b, s_kind == RETRO_COMPUTER ? "BAT%s %d%%" : "%s%d%%",
             !charging ? "" : plain ? "+" : LV_SYMBOL_CHARGE " ", pct);
    put(T_BATT, b);
    if (s_kind == RETRO_TELETEXT) snprintf(b, sizeof b, "%d", notifs);
    else if (s_kind == RETRO_ARCADE) snprintf(b, sizeof b, notifs ? "MSG %d" : "", notifs);
    else if (s_kind == RETRO_COMPUTER) snprintf(b, sizeof b, "MSG %d", notifs);
    else snprintf(b, sizeof b, notifs ? LV_SYMBOL_BELL " %d" : "", notifs);
    put(T_NOTIF, b);
    put(T_LINK, s_kind == RETRO_TELETEXT ? (linked ? _("relié") : _("absent")) : linked ? LV_SYMBOL_BLUETOOTH : "");
    lv_obj_invalidate(s_root);                   /* shields, invaders */
}

void face_retro_set_steps(long steps)
{
    if (steps == s_steps) return;
    s_steps = steps;
    char b[32] = "";
    if (steps >= 0) {
        if (s_kind == RETRO_ARCADE) snprintf(b, sizeof b, "%05ld", steps);
        else if (s_kind == RETRO_COMPUTER) snprintf(b, sizeof b, "STEPS %ld", steps);
        else if (s_kind == RETRO_TELETEXT) snprintf(b, sizeof b, "%ld", steps);
        else snprintf(b, sizeof b, WALK " %ld", steps);
    }
    put(T_STEPS, b);
    if (s_kind == RETRO_RADIO) lv_obj_invalidate(s_root);
}
