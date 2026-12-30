/* face_console.c — see face_console.h. The panel is one draw callback, the texts are labels. */
#include "face_console.h"
#include <string.h>
#include "fonts/fonts.h"
#include "i18n.h"

#define SIDE   58                /* width of the left column */
#define BAR    18                /* height of the top and bottom bars */
#define GAP    4
#define TX     (SIDE + 8)        /* left edge of the content */

#define AMBER  0xB9804A
#define PALE   0xD8DEE6
#define SLATE  0x4C6078
#define STEEL  0x7F9BB5
#define NAVY   0x34465A
#define RED    0xB8392C
#define DIM    0x1C222A

/* side blocks between the two elbows */
enum { B_BATT, B_NOTIF, B_LINK, B_N };
static const int16_t BLOCK_Y[B_N + 1] = { 62, 102, 142, 182 };

static lv_obj_t *s_root, *s_panel, *s_time, *s_date, *s_yday, *s_steps, *s_side[B_N];
static int s_last_min = -1, s_last_day = -1, s_pct = -1, s_notifs = -1;
static bool s_chg, s_link;

static void box(lv_layer_t *l, const lv_area_t *o, int x1, int y1, int x2, int y2, int r, uint32_t c)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = r;
    d.bg_color = lv_color_hex(c);
    lv_area_t a = { o->x1 + x1, o->y1 + y1, o->x1 + x2 - 1, o->y1 + y2 - 1 };
    lv_draw_rect(l, &d, &a);
}

static uint32_t batt_color(void) { return s_pct <= 15 && !s_chg ? RED : PALE; }

static void draw_cb(lv_event_t *ev)
{
    lv_layer_t *l = lv_event_get_layer(ev);
    lv_area_t o;
    lv_obj_get_coords(s_panel, &o);
    const int top = BLOCK_Y[0] - GAP, bot = BLOCK_Y[B_N];

    /* elbows: a rounded box, trimmed, then hollowed out with a rounded black one */
    box(l, &o, 0, 0, 160, 110, 26, SLATE);
    box(l, &o, 0, 130, 160, 240, 26, NAVY);
    box(l, &o, 0, top, 240, bot, 0, 0);
    box(l, &o, SIDE, BAR, 300, 120, 16, 0);
    box(l, &o, SIDE, 120, 300, 240 - BAR, 16, 0);
    box(l, &o, 118, 0, 240, BAR, 0, 0);
    box(l, &o, 118, 240 - BAR, 240, 240, 0, 0);

    /* rest of the bars, with a rounded end cap */
    box(l, &o, 118 + GAP, 0, 176, BAR, 0, AMBER);
    box(l, &o, 176 + GAP, 0, 208, BAR, 0, STEEL);
    box(l, &o, 208 + GAP, 0, 240, BAR, BAR / 2, PALE);
    box(l, &o, 208 + GAP, 0, 226, BAR, 0, PALE);
    box(l, &o, 118 + GAP, 240 - BAR, 150, 240, 0, STEEL);
    box(l, &o, 150 + GAP, 240 - BAR, 208, 240, 0, AMBER);
    box(l, &o, 208 + GAP, 240 - BAR, 240, 240, BAR / 2, SLATE);
    box(l, &o, 208 + GAP, 240 - BAR, 226, 240, 0, SLATE);

    const uint32_t c[B_N] = { batt_color(), s_notifs > 0 ? AMBER : DIM, s_link ? STEEL : DIM };
    for (int i = 0; i < B_N; i++) box(l, &o, 0, BLOCK_Y[i], SIDE, BLOCK_Y[i + 1] - GAP, 0, c[i]);

    /* battery gauge: ten cells */
    int lit = (s_pct + 5) / 10;
    if (s_pct > 0 && !lit) lit = 1;
    for (int i = 0; i < 10; i++)
        box(l, &o, TX + 4 + i * 17, 200, TX + 4 + i * 17 + 13, 212, 2, i < lit ? batt_color() : DIM);
}

static void bubble(lv_obj_t *o)
{
    lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *text(const lv_font_t *f, uint32_t c, lv_align_t al, int x, int y)
{
    lv_obj_t *l = lv_label_create(s_root);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(c), 0);
    lv_label_set_text(l, "");
    lv_obj_align(l, al, x, y);
    bubble(l);
    return l;
}

/* "févr." -> "FÉVR": upper case for ASCII and Latin-1, without the full stop */
static void caps(char *d, size_t n, const char *s)
{
    size_t k = 0;
    for (; *s && k + 1 < n; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '.') continue;
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (k && (unsigned char)d[k - 1] == 0xC3 && c >= 0xA0 && c <= 0xBE) c -= 32;
        d[k++] = (char)c;
    }
    d[k] = 0;
}

lv_obj_t *face_console_create(lv_obj_t *parent)
{
    s_last_min = s_last_day = s_pct = s_notifs = -1;
    s_root = lv_obj_create(parent);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, 240, 240);
    lv_obj_set_style_bg_color(s_root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    bubble(s_root);
    s_panel = lv_obj_create(s_root);
    lv_obj_remove_style_all(s_panel);
    lv_obj_set_size(s_panel, 240, 240);
    lv_obj_add_event_cb(s_panel, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    bubble(s_panel);

    s_date  = text(&font_cond_24, AMBER, LV_ALIGN_TOP_RIGHT, -6, 23);
    s_time  = text(&font_cond_84, PALE, LV_ALIGN_TOP_RIGHT, -6, 63);
    s_yday  = text(&font_cond_24, STEEL, LV_ALIGN_TOP_LEFT, TX + 4, 160);
    s_steps = text(&font_cond_24, PALE, LV_ALIGN_TOP_RIGHT, -6, 160);
    for (int i = 0; i < B_N; i++)
        s_side[i] = text(&font_cond_24, 0x000000, LV_ALIGN_TOP_RIGHT, -(240 - SIDE) - 5, BLOCK_Y[i] + 2);
    lv_label_set_text(s_side[B_LINK], LV_SYMBOL_BLUETOOTH);
    return s_root;
}

void face_console_set_time(const struct tm *tm, bool force)
{
    static const char *const JOURS[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    static const char *const MOIS[] = { N_("janv."), N_("févr."), N_("mars"), N_("avr."), N_("mai"), N_("juin"),
                                        N_("juil."), N_("août"), N_("sept."), N_("oct."), N_("nov."), N_("déc.") };
    if (force || tm->tm_min != s_last_min) {
        lv_label_set_text_fmt(s_time, "%02d:%02d", tm->tm_hour, tm->tm_min);
        s_last_min = tm->tm_min;
    }
    if (force || tm->tm_yday != s_last_day) {
        char j[16], m[16];
        caps(j, sizeof(j), _(JOURS[tm->tm_wday % 7]));
        caps(m, sizeof(m), _(MOIS[tm->tm_mon % 12]));
        lv_label_set_text_fmt(s_date, "%s %d %s", j, tm->tm_mday, m);
        lv_label_set_text_fmt(s_yday, "%d.%03d", tm->tm_year + 1900, tm->tm_yday + 1);
        s_last_day = tm->tm_yday;
    }
}

void face_console_set_status(int pct, bool charging, bool linked, int notifs)
{
    if (pct == s_pct && charging == s_chg && linked == s_link && notifs == s_notifs) return;
    s_pct = pct; s_chg = charging; s_link = linked; s_notifs = notifs;
    /* the block fits three characters and a sign: no % while charging or at 100 */
    lv_label_set_text_fmt(s_side[B_BATT], "%s%d%s", charging && pct < 100 ? LV_SYMBOL_CHARGE " " : "", pct,
                          charging || pct >= 100 ? "" : "%");
    if (notifs > 0) lv_label_set_text_fmt(s_side[B_NOTIF], LV_SYMBOL_BELL " %d", notifs);
    else lv_label_set_text(s_side[B_NOTIF], "");
    lv_obj_invalidate(s_panel);
}

void face_console_set_steps(long steps)
{
    if (steps < 0) lv_label_set_text(s_steps, "");
    else lv_label_set_text_fmt(s_steps, "\xEF\x95\x94 %ld", steps);
}
