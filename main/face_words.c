/* face_words.c — see face_words.h. The grid is one draw callback, no object per letter. */
#include "face_words.h"
#include <string.h>
#include "fonts/fonts.h"
#include "i18n.h"

#define X0   10
#define Y0   6
#define DX   20
#define DY   20
#define DIM  0x24303F

static lv_obj_t *s_root, *s_grid, *s_date, *s_stat;
static uint16_t s_lit[WT_ROWS];
static int s_last_min = -1, s_lang = -1, s_min;

static lv_color_t row_color(int r)                /* warm at the top, cool at the bottom */
{
    return lv_color_mix(lv_color_hex(0x5FE0D0), lv_color_hex(0xFFC35A), (uint8_t)(r * 255 / (WT_ROWS - 1)));
}

static void draw_cb(lv_event_t *ev)
{
    lv_layer_t *layer = lv_event_get_layer(ev);
    lv_area_t o;
    lv_obj_get_coords(s_grid, &o);
    const char *const *g = wt_grid(i18n_get());
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font = &font_title_20;
    d.align = LV_TEXT_ALIGN_CENTER;
    d.text_local = 1;
    for (int r = 0; r < WT_ROWS; r++)
        for (int c = 0; c < WT_COLS; c++) {
            char t[2] = { g[r][c], 0 };
            lv_area_t a = { o.x1 + X0 + c * DX, o.y1 + Y0 + r * DY, 0, 0 };
            a.x2 = a.x1 + DX - 1;
            a.y2 = a.y1 + DY + 3;
            d.color = s_lit[r] >> c & 1 ? row_color(r) : lv_color_hex(DIM);
            d.text = t;
            lv_draw_label(layer, &d, &a);
        }
    lv_draw_rect_dsc_t q;                         /* minutes in between: 0 to 4 dots */
    lv_draw_rect_dsc_init(&q);
    q.radius = LV_RADIUS_CIRCLE;
    for (int i = 0; i < 4; i++) {
        lv_area_t a = { o.x1 + 99 + i * 12, o.y1 + 215, 0, 0 };
        a.x2 = a.x1 + 5;
        a.y2 = a.y1 + 5;
        q.bg_color = i < s_min % 5 ? row_color(WT_ROWS - 1) : lv_color_hex(DIM);
        lv_draw_rect(layer, &q, &a);
    }
}

static void bubble(lv_obj_t *o)
{
    lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *text(lv_align_t al, int x)
{
    lv_obj_t *l = lv_label_create(s_root);
    lv_obj_set_style_text_font(l, &font_text_16, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0x8796AA), 0);
    lv_label_set_text(l, "");
    lv_obj_align(l, al, x, -8);
    bubble(l);
    return l;
}

lv_obj_t *face_words_create(lv_obj_t *parent)
{
    s_last_min = -1;
    s_root = lv_obj_create(parent);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, 240, 240);
    lv_obj_set_style_bg_color(s_root, lv_color_hex(0x05080D), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    bubble(s_root);
    s_grid = lv_obj_create(s_root);
    lv_obj_remove_style_all(s_grid);
    lv_obj_set_size(s_grid, 240, 240);
    lv_obj_add_event_cb(s_grid, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    bubble(s_grid);
    s_date = text(LV_ALIGN_BOTTOM_LEFT, 12);
    s_stat = text(LV_ALIGN_BOTTOM_RIGHT, -12);
    return s_root;
}

void face_words_set_time(const struct tm *tm, bool force)
{
    static const char *const JOURS[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    if (!force && tm->tm_min == s_last_min && s_lang == i18n_get()) return;
    s_last_min = s_min = tm->tm_min;
    s_lang = i18n_get();
    wt_light(s_lang, tm->tm_hour, tm->tm_min, s_lit);
    lv_label_set_text_fmt(s_date, "%s %d", _(JOURS[tm->tm_wday % 7]), tm->tm_mday);
    lv_obj_invalidate(s_grid);
}

void face_words_set_status(int pct, bool charging, bool linked, int notifs)
{
    char b[32];
    lv_snprintf(b, sizeof(b), "%s%d%%", charging ? LV_SYMBOL_CHARGE : "", pct);
    if (notifs > 0) lv_label_set_text_fmt(s_stat, LV_SYMBOL_BELL "%d", notifs);
    else lv_label_set_text(s_stat, b);
    lv_obj_set_style_text_color(s_stat, lv_color_hex(notifs > 0 ? 0xFFC35A : pct <= 15 && !charging ? 0xFF6B5E
                                                     : linked ? 0x8796AA : 0x4A5666), 0);
}
