/*
 * app_alarm.c — "Alarm": the alarm set on the watch (large buttons, steps of
 * 5 minutes), the next ring whatever its origin, and the ringing screen.
 * The timing is in alarm.c. Leaving while it rings snoozes, never stops: only
 * the green button does, and it also ends quiet mode.
 */
#include <stdio.h>
#include <time.h>
#include "app.h"
#include "ui.h"
#include "ui_kit.h"
#include "i18n.h"
#include "alarm.h"
#include "display.h"
#include "settings.h"
#include "wclock.h"

extern const app_t app_alarm;

static lv_obj_t *v_root, *v_h, *v_m, *v_on, *v_rep, *v_next;
static bool s_dirty;

static const uint8_t REP[3] = { ALARM_ONCE, ALARM_WEEKDAYS, ALARM_DAILY };

void alarm_text(char *b, size_t n)           /* "Tue 06:30", or "" */
{
    static const char *const D[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    int64_t t = alarm_next_ring(NULL);
    struct tm tm;
    time_t tt = (time_t)t;
    gmtime_r(&tt, &tm);
    if (t) snprintf(b, n, "%s %02d:%02d", _(D[tm.tm_wday % 7]), tm.tm_hour, tm.tm_min);
    else b[0] = 0;
}

static void refresh(void)
{
    if (!v_h) return;
    const alarm_t *a = alarm_own();
    lv_label_set_text_fmt(v_h, "%02d", a->h);
    lv_label_set_text_fmt(v_m, "%02d", a->m);
    lv_obj_set_style_text_color(v_h, a->on ? C_FG : C_DIM, 0);
    lv_obj_set_style_text_color(v_m, a->on ? C_FG : C_DIM, 0);
    lv_obj_set_style_bg_color(v_on, a->on ? C_OK : C_OFF, 0);
    lv_label_set_text(lv_obj_get_child(v_on, 0), a->on ? "ON" : "OFF");
    lv_buttonmatrix_clear_button_ctrl_all(v_rep, LV_BUTTONMATRIX_CTRL_CHECKED);
    for (int i = 0; i < 3; i++) if (REP[i] == a->rep) lv_buttonmatrix_set_button_ctrl(v_rep, i, LV_BUTTONMATRIX_CTRL_CHECKED);
    char b[24];
    bool phone;
    alarm_text(b, sizeof b);
    alarm_next_ring(&phone);
    if (!b[0]) lv_label_set_text(v_next, _("Aucune alarme"));
    else lv_label_set_text_fmt(v_next, LV_SYMBOL_BELL " %s%s%s", b, phone ? " · " : "", phone ? _("téléphone") : "");
}

static void step_cb(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e);
    if (c != LV_EVENT_SHORT_CLICKED && c != LV_EVENT_LONG_PRESSED_REPEAT) return;
    int d = (int)(intptr_t)lv_event_get_user_data(e);
    alarm_t *a = alarm_own();
    if (d == 60 || d == -60) a->h = (uint8_t)((a->h + 24 + d / 60) % 24);
    else a->m = (uint8_t)((a->m / 5 * 5 + 60 + d) % 60);
    a->on = 1;                               /* setting a time means wanting it */
    s_dirty = true;
    refresh();
}

static void commit(void)
{
    if (!s_dirty) return;
    s_dirty = false;
    alarm_changed();
}

static void on_cb(lv_event_t *e) { alarm_own()->on ^= 1; s_dirty = true; commit(); refresh(); }

static void rep_cb(lv_event_t *e)
{
    uint32_t i = lv_buttonmatrix_get_selected_button(v_rep);
    if (i > 2) return;
    alarm_own()->rep = REP[i];
    s_dirty = true;
    commit();
    refresh();
}

/* released: save the new time and show the next ring */
static void up_cb(lv_event_t *e) { commit(); refresh(); }

static void plus_minus(int x, int d, const char *t, int y)
{
    lv_obj_t *b = ui_button(v_root, t, C_CARD, NULL, NULL);
    lv_obj_set_size(b, 68, 34);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_text_font(lv_obj_get_child(b, 0), &font_title_20, 0);
    lv_obj_add_event_cb(b, step_cb, LV_EVENT_ALL, (void *)(intptr_t)d);
    lv_obj_add_event_cb(b, up_cb, LV_EVENT_CLICKED, NULL);     /* after the steps, also after a long press */
}

static lv_obj_t *number(int x)
{
    lv_obj_t *l = ui_label(v_root, &font_num_44, C_FG, "");
    lv_obj_set_width(l, 68);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(l, x, 76);
    return l;
}

static void snooze_cb(lv_event_t *e)
{
    alarm_snooze();
    ui_toast(_("Rappel dans 10 min"));
    app_close();
}

static void stop_cb(lv_event_t *e)
{
    alarm_stop();
    if (settings_get()->dnd && !settings_get()->saver) ui_set_quiet(false);
    app_close();
}

static void build(void)
{
    lv_obj_clean(v_root);
    v_h = v_m = v_on = v_rep = v_next = NULL;
    if (alarm_ringing()) {
        struct tm tm;
        wclock_local_tm(&tm);
        lv_obj_t *i = ui_label(v_root, &font_title_20, C_WARN, LV_SYMBOL_BELL);
        lv_obj_align(i, LV_ALIGN_TOP_MID, 0, 6);
        char b[8];
        snprintf(b, sizeof b, "%02d:%02d", tm.tm_hour, tm.tm_min);
        lv_obj_t *t = ui_label(v_root, &font_time_72, C_FG, b);
        lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 40);
        lv_obj_t *z = ui_button(v_root, _("Encore 10 min"), C_CARD, snooze_cb, NULL);
        lv_obj_set_size(z, 216, 50);
        lv_obj_align(z, LV_ALIGN_TOP_MID, 0, 122);
        lv_obj_set_style_text_font(lv_obj_get_child(z, 0), &font_title_20, 0);
        lv_obj_t *s = ui_button(v_root, _("Je suis debout"), lv_color_hex(0x15803D), stop_cb, NULL);
        lv_obj_set_size(s, 216, 50);
        lv_obj_align(s, LV_ALIGN_TOP_MID, 0, 180);
        lv_obj_set_style_text_font(lv_obj_get_child(s, 0), &font_title_20, 0);
        return;
    }
    ui_header(v_root, _("Alarme"));
    plus_minus(8, 60, "+", 42);
    plus_minus(88, 5, "+", 42);
    v_h = number(8);
    lv_obj_t *c = ui_label(v_root, &font_num_44, C_DIM, ":");
    lv_obj_set_pos(c, 76, 74);
    v_m = number(88);
    plus_minus(8, -60, "-", 126);
    plus_minus(88, -5, "-", 126);
    v_on = ui_button(v_root, "", C_OFF, on_cb, NULL);
    lv_obj_set_size(v_on, 66, 118);
    lv_obj_set_pos(v_on, 166, 42);
    lv_obj_set_style_text_font(lv_obj_get_child(v_on, 0), &font_title_20, 0);
    static const char *map[4];
    map[0] = _("Une fois"); map[1] = _("Lu-Ve"); map[2] = _("7j/7"); map[3] = "";
    v_rep = ui_segmented(v_root, map, rep_cb);
    lv_obj_set_size(v_rep, 224, 38);
    lv_obj_set_pos(v_rep, 8, 168);
    v_next = ui_label(v_root, &font_text_16, C_DIM, "");
    lv_obj_align(v_next, LV_ALIGN_TOP_MID, 0, 213);
    refresh();
}

static void build_async(void *p) { if (v_root) build(); }

static void create(lv_obj_t *scr)
{
    v_root = scr;
    build();
}

static void destroy(void) { v_root = v_h = v_m = v_on = v_rep = v_next = NULL; }

static void on_show(void) { if (v_root) build(); }

static void on_hide(void)
{
    commit();
    /* button or swipe while it rings: snooze; a call shown on top changes nothing */
    if (alarm_ringing() && (app_leaving_for_good() || !display_is_on())) alarm_snooze();
}

static bool on_event(int code)
{
    if (v_root) lv_async_call(build_async, NULL);
    return code == 1;                        /* 1 = rings: show it, 2 = nobody answered */
}

static bool no_interrupt(void) { return alarm_ringing(); }

const app_t app_alarm = {
    .name = N_("Alarme"),
    .icon = LV_SYMBOL_BELL,
    .color = 0xE0A458,
    .create = create,
    .destroy = destroy,
    .on_show = on_show,
    .on_hide = on_hide,
    .on_event = on_event,
    .no_interrupt = no_interrupt,
    .screen_timeout_ms = 20000,
};
