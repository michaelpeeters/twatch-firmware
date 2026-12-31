/* remote_test.c — see remote_test.h. One command per line; every answer line starts with "@". */
#include "sdkconfig.h"
#if CONFIG_TW_REMOTE_TEST
#include "remote_test.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include "driver/uart.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/base64.h"
#include "nvs.h"
#include "lvgl.h"
#include "src/others/snapshot/lv_snapshot.h"
#include "app.h"
#include "app_events.h"
#include "axp202.h"
#include "ble.h"
#include "display.h"
#include "motion.h"
#include "ota.h"
#include "power.h"
#include "settings.h"
#include "ui.h"
#include "webrx_cfg.h"

static char s_cmd[200];
static SemaphoreHandle_t s_done;

/* ---- a second, scripted finger ---- */
static struct { int x1, y1, x2, y2, n, i; } s_f;

static void finger_cb(lv_indev_t *in, lv_indev_data_t *d)
{
    if (s_f.i <= s_f.n && s_f.n) {
        d->point.x = s_f.x1 + (s_f.x2 - s_f.x1) * s_f.i / s_f.n;
        d->point.y = s_f.y1 + (s_f.y2 - s_f.y1) * s_f.i / s_f.n;
        d->state = LV_INDEV_STATE_PRESSED;
        s_f.i++;
    } else {
        d->point.x = s_f.x2;
        d->point.y = s_f.y2;
        d->state = LV_INDEV_STATE_RELEASED;
        s_f.n = 0;
    }
}

/* ---- texts on the screen ---- */
static uint32_t utf8_next(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    int n = *s < 0x80 ? 0 : *s < 0xE0 ? 1 : *s < 0xF0 ? 2 : 3;
    uint32_t c = n == 0 ? *s : *s & (0x3F >> n);
    s++;
    while (n-- && *s) c = c << 6 | (*s++ & 0x3F);
    *p = (const char *)s;
    return c;
}

static bool glyphs_missing(const lv_font_t *f, const char *t)
{
    while (*t) {
        uint32_t c = utf8_next(&t);
        lv_font_glyph_dsc_t g;
        if (c < 32) continue;
        if (!lv_font_get_glyph_dsc(f, &g, c, 0) || g.is_placeholder) return true;
    }
    return false;
}

/* "@T x1 y1 x2 y2 height flags text": G no glyph for a character, W wider than the screen, I invisible (outside) */
static void dump(lv_obj_t *o)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
    if (lv_obj_check_type(o, &lv_label_class)) {
        const char *t = lv_label_get_text(o);
        const lv_font_t *f = lv_obj_get_style_text_font(o, 0);
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        char fl[5] = "-";
        int k = 0;
        lv_label_long_mode_t m = lv_label_get_long_mode(o);
        if (glyphs_missing(f, t)) fl[k++] = 'G';
        if ((a.x1 < 0 || a.x2 >= 240) && m != LV_LABEL_LONG_SCROLL && m != LV_LABEL_LONG_SCROLL_CIRCULAR) fl[k++] = 'W';
        if (!lv_obj_is_visible(o)) fl[k++] = 'I';
        if (*t) {
            printf("@T %d %d %d %d %d %s ", (int)a.x1, (int)a.y1, (int)a.x2, (int)a.y2, (int)lv_font_get_line_height(f), fl);
            for (; *t; t++) { if (*t == '\n') printf("\\n"); else putchar(*t); }
            putchar('\n');
        }
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) dump(lv_obj_get_child(o, i));
}

/* what a finger on the first visible label with t in it would press; buttons only, or anything that can be clicked */
static lv_obj_t *find(lv_obj_t *o, const char *t, bool buttons)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return NULL;
    if (lv_obj_check_type(o, &lv_label_class) && strstr(lv_label_get_text(o), t)) {
        while (o && !lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE)) o = lv_obj_get_parent(o);
        return buttons && o && !lv_obj_check_type(o, &lv_button_class) ? NULL : o;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        lv_obj_t *r = find(lv_obj_get_child(o, i), t, buttons);
        if (r) return r;
    }
    return NULL;
}

/* a question lies over the screen: that is the picture then */
static bool top_shown(void)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(lv_layer_top()); i++)
        if (!lv_obj_has_flag(lv_obj_get_child(lv_layer_top(), i), LV_OBJ_FLAG_HIDDEN)) return true;
    return false;
}

static void shot(void)
{
    lv_draw_buf_t *b = lv_snapshot_take(top_shown() ? lv_layer_top() : lv_screen_active(), LV_COLOR_FORMAT_RGB565);
    if (!b) { printf("@ERR no memory for a picture\n"); return; }
    static unsigned char line[660];
    for (int y = 0; y < (int)b->header.h; y++) {
        size_t n;
        mbedtls_base64_encode(line, sizeof line, &n, b->data + y * b->header.stride, b->header.w * 2);
        printf("@P %d %s\n", y, line);
        if (y % 8 == 0) vTaskDelay(1);
    }
    lv_draw_buf_destroy(b);
}

/* current from USB; the mean without the highest and lowest tenth, radio peaks hide small differences */
static int s_amps_s, s_amps_ua;

static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void amps_task(void *arg)
{
    int n = s_amps_s * 20, k = 0;
    int *a = heap_caps_malloc(n * sizeof *a, MALLOC_CAP_SPIRAM);
    s_amps_ua = 0;
    axp_test_meter(true);
    vTaskDelay(pdMS_TO_TICKS(1000));
    while (a && k < n) { a[k++] = axp_test_usb_ua(); vTaskDelay(pdMS_TO_TICKS(50)); }
    axp_test_meter(false);
    if (a) {
        int64_t sum = 0;
        qsort(a, n, sizeof *a, cmp_int);
        for (k = n / 10; k < n - n / 10; k++) sum += a[k];
        s_amps_ua = sum / (n - 2 * (n / 10));
    }
    free(a);
    vTaskDelete(NULL);
}

/* prints the acceleration sensor 10 times a second: "@M ms x y z screen" */
static int s_move_s;
static void move_task(void *arg)
{
    int16_t x, y, z;
    for (int i = 0; i < s_move_s * 10; i++) {
        if (motion_accel_read(&x, &y, &z))
            printf("@M %lu %d %d %d %d\n", (unsigned long)(esp_timer_get_time() / 1000), x, y, z, display_is_on());
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    printf("@M end\n");
    vTaskDelete(NULL);
}

static void wake(void)
{
    display_glance_end();
    if (!display_is_on()) { ui_on_wake(); display_set_on(true); }
    lv_display_trigger_activity(NULL);
}

void remote_test_run(void)
{
    char *a = strchr(s_cmd, ' ');
    if (a) *a++ = 0; else a = "";
    const char *c = s_cmd;
    int v[4] = { 0 }, n = sscanf(a, "%d %d %d %d", &v[0], &v[1], &v[2], &v[3]);
    bool ok = true;
    if (strcmp(c, "state") && strcmp(c, "sleep") && strcmp(c, "battery") && strcmp(c, "vdd") && strcmp(c, "move") && strncmp(c, "amps", 4) &&
        !(display_is_on() && (!strcmp(c, "tap") || !strcmp(c, "hold") || !strcmp(c, "swipe")))) wake();
    if (!strcmp(c, "state")) {
        ble_info_t bi;
        ble_get_info(&bi);
        printf("@S version=%s slot=%s up=%d screen=%d ble=%d quiet=%d saver=%d battery=%d plugged=%d face=%d lang=%d heap=%u min=%u block=%u reset=%d\n",
               esp_app_get_description()->version, esp_ota_get_running_partition()->label, (int)(esp_timer_get_time() / 1000000),
               display_is_on(), bi.state, settings_get()->dnd, settings_get()->saver, power_percent(), power_vbus(),
               settings_get()->watchface, settings_get()->lang, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
               (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
               (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (int)esp_reset_reason());
    }
    else if (!strcmp(c, "wake")) {}
    else if (!strcmp(c, "sleep")) { display_set_on(false); ui_release_idle(); }
    else if (!strcmp(c, "screen") && n == 1) ui_test_screen(v[0]);
    else if (!strcmp(c, "face") && n == 1) ui_test_face(v[0]);
    else if (!strcmp(c, "lang") && n == 1) ui_test_lang(v[0]);
    else if (!strcmp(c, "app") && n == 1 && v[0] >= 0 && v[0] < g_app_count) app_open(g_apps[v[0]]);
    else if (!strcmp(c, "apps")) printf("@N %d\n", g_app_count);
    else if (!strcmp(c, "tap") && n == 2) { s_f.x1 = s_f.x2 = v[0]; s_f.y1 = s_f.y2 = v[1]; s_f.i = 0; s_f.n = 3; }
    else if (!strcmp(c, "hold") && n == 2) { s_f.x1 = s_f.x2 = v[0]; s_f.y1 = s_f.y2 = v[1]; s_f.i = 0; s_f.n = 30; }
    else if (!strcmp(c, "glance")) {                             /* as after raising the wrist */
        display_set_on(false);
        ui_go_home_or_app();
        ui_on_wake();
        display_set_glance(display_level());
    }
    else if (!strcmp(c, "vdd") && n == 1) axp_set_vdd(v[0]);
    else if (!strcmp(c, "amps") && n == 1) {                     /* measures for that many seconds; ask with "amps?" */
        s_amps_s = v[0];
        ok = xTaskCreate(amps_task, "amps", 3072, NULL, 3, NULL) == pdPASS;
    }
    else if (!strcmp(c, "amps?")) printf("@N %d\n", s_amps_ua);
    else if (!strcmp(c, "move") && n == 1) {                     /* records movements for that many seconds */
        s_move_s = v[0];
        ok = xTaskCreate(move_task, "move", 3072, NULL, 3, NULL) == pdPASS;
    }
    else if (!strcmp(c, "swipe") && n == 4) { s_f.x1 = v[0]; s_f.y1 = v[1]; s_f.x2 = v[2]; s_f.y2 = v[3]; s_f.i = 0; s_f.n = 8; }
    else if (!strcmp(c, "press")) {
        lv_obj_t *o = NULL;
        for (int i = 0; i < 4 && !o; i++) o = find(i & 1 ? lv_screen_active() : lv_layer_top(), a, i < 2);
        ok = o && !lv_obj_has_state(o, LV_STATE_DISABLED);
        if (ok) lv_obj_send_event(o, LV_EVENT_CLICKED, NULL);
    }
    else if (!strcmp(c, "texts")) { lv_obj_update_layout(lv_screen_active()); dump(lv_screen_active()); dump(lv_layer_top()); }
    else if (!strcmp(c, "shot")) shot();
    else if (!strcmp(c, "battery") && n == 1) { power_test_percent(v[0]); if (ui_on_power()) wake(); }
    else if (!strcmp(c, "time") && n >= 1) {                     /* only this clock, until the next sync or restart */
        struct timeval tv = { .tv_sec = v[0] };
        settimeofday(&tv, NULL);
        ui_on_time_changed();
    }
    else if (!strcmp(c, "ap")) printf("@A %s %s\n", ota_ssid(), ota_password());
    else if (!strcmp(c, "wifi")) {                                /* wifi NAME<tab>PASSWORD */
        char *p = strchr(a, '\t');
        wrx_cfg_t *w = p ? heap_caps_malloc(sizeof *w, MALLOC_CAP_SPIRAM) : NULL;
        ok = false;
        if (w) {
            *p++ = 0;
            wrx_cfg_load(w);
            strlcpy(w->ssid[0], a, sizeof w->ssid[0]);
            strlcpy(w->pass[0], p, sizeof w->pass[0]);
            esp_err_t e = wrx_cfg_save(w);
            ok = e == ESP_OK;
            nvs_stats_t st;
            nvs_get_stats(NULL, &st);
            printf("@N %s, NVS used %u free %u\n", esp_err_to_name(e), (unsigned)st.used_entries, (unsigned)st.free_entries);
            memset(w, 0, sizeof *w);
            free(w);
        }
    }
    else if (!strcmp(c, "save")) settings_save();
    else if (!strcmp(c, "restart")) esp_restart();
    else ok = false;
    printf(ok ? "@OK\n" : "@ERR\n");
    memset(s_cmd, 0, sizeof s_cmd);                               /* may have held a password */
    xSemaphoreGive(s_done);
}

static void rx_task(void *arg)
{
    static char l[sizeof s_cmd];
    size_t n = 0;
    for (;;) {
        char ch;
        if (uart_read_bytes(UART_NUM_0, &ch, 1, portMAX_DELAY) != 1) continue;
        if (ch != '\n') { if (n < sizeof l - 1) l[n++] = ch; continue; }
        l[n] = 0;
        if (n) {
            memcpy(s_cmd, l, n + 1);
            memset(l, 0, sizeof l);
            if (app_post_simple(EV_TEST, 0)) xSemaphoreTake(s_done, portMAX_DELAY);
        }
        n = 0;
    }
}

void remote_test_start(void)
{
    /* a clock that does not change with the processor's speed */
    const uart_config_t c = { .baud_rate = 115200, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
                              .stop_bits = UART_STOP_BITS_1, .source_clk = UART_SCLK_REF_TICK };
    uart_driver_install(UART_NUM_0, 1024, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_0, &c);
    power_hold_nosleep(true);                                     /* the port is deaf in light sleep */
    s_done = xSemaphoreCreateBinary();
    lv_indev_t *f = lv_indev_create();
    lv_indev_set_type(f, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(f, finger_cb);
    xTaskCreate(rx_task, "rtest", 3584, NULL, 3, NULL);
    printf("@READY\n");
}
#endif
