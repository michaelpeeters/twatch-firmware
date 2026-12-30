/*
 * face_earth.c — see face_earth.h.
 *
 * The view never moves, so the day and night pictures are projected on the PC
 * (tools/gen_earth.py → earth.bin). Here only the lighting is computed: one dot
 * product per pixel with the direction of the sun, at most every 2 minutes and
 * only while the face is shown.
 */
#include "face_earth.h"
#include <math.h>
#include <stdlib.h>
#include "fonts/fonts.h"
#include "i18n.h"
#include "settings.h"
#include "esp_heap_caps.h"

#define W    240
#define H    240
/* same view as tools/gen_earth.py */
#define Y0   60
#define CX   120.0f
#define CY   214.0f
#define R    150.0f
#define LAT0 19.6f
#define LON0 8.0f
#define RAD  0.017453293f
#define GLOW 13.0f                 /* atmosphere, pixels outside the disc */
#define LIGHT_PERIOD_S 120

extern const uint8_t earth_start[] asm("_binary_earth_bin_start");

static lv_obj_t *s_root, *s_img, *s_time, *s_day, *s_stat, *s_notif;
static uint16_t *s_px;
static lv_image_dsc_t s_dsc;
static time_t s_lit;
static int s_last_min = -1, s_last_day = -1;

/* ------------------------------------------------------------------ */
void face_earth_sun(time_t utc, float v[3])
{
    double d = (double)utc / 86400.0 - 10957.5;                      /* days since J2000 */
    double g = fmod(357.529 + 0.98560028 * d, 360.0) * M_PI / 180;
    double q = fmod(280.459 + 0.98564736 * d, 360.0);
    double l = (q + 1.915 * sin(g) + 0.020 * sin(2 * g)) * M_PI / 180;
    double e = 23.439 * M_PI / 180;
    double dec = asin(sin(e) * sin(l));
    double ra = atan2(cos(e) * sin(l), cos(l));
    double gmst = fmod(18.697374558 + 24.06570982441908 * d, 24.0) * M_PI / 12;
    float h = (float)(ra - gmst) - LON0 * RAD;                       /* subsolar longitude, from the centre */
    float cd = cosf((float)dec), sd = sinf((float)dec), p = LAT0 * RAD;
    v[0] = cd * sinf(h);
    v[1] = sd * cosf(p) - cd * cosf(h) * sinf(p);
    v[2] = sd * sinf(p) + cd * cosf(h) * cosf(p);
}

static inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static inline float smooth(float a, float b, float x) { x = clamp01((x - a) / (b - a)); return x * x * (3 - 2 * x); }

static inline uint16_t pack(float r, float g, float b)               /* 0..1 */
{
    return (uint16_t)((int)(clamp01(r) * 31 + .5f) << 11 | (int)(clamp01(g) * 63 + .5f) << 5 | (int)(clamp01(b) * 31 + .5f));
}

static void light_up(time_t utc)
{
    const uint16_t *day = (const uint16_t *)earth_start, *night = day + W * (H - Y0);
    float s[3];
    face_earth_sun(utc, s);
    for (int y = 0; y < H; y++) {
        float ny = (CY - y - .5f) / R;
        uint16_t *o = s_px + y * W;
        for (int x = 0; x < W; x++, o++) {
            float nx = (x + .5f - CX) / R, r2 = nx * nx + ny * ny;
            if (r2 >= 1.0f) {                                        /* sky */
                float out = (sqrtf(r2) - 1.0f) * R;
                if (out >= GLOW) { *o = 0; continue; }
                float k = 1 - out / GLOW, sun = smooth(-.35f, .5f, (nx * s[0] + ny * s[1]) / sqrtf(r2));
                k = k * k * (.12f + .88f * sun);
                *o = pack(.25f * k, .55f * k, k);
                continue;
            }
            if (y < Y0) { *o = 0; continue; }
            float nz = sqrtf(1 - r2), dot = nx * s[0] + ny * s[1] + nz * s[2];
            float w = smooth(-.10f, .14f, dot);
            int i = (y - Y0) * W + x;
            float r = 0, g = 0, b = 0;
            if (w > 0) {
                float k = w * (.45f + .75f * clamp01(dot));
                uint16_t c = day[i];
                r = (c >> 11) / 31.0f * k; g = (c >> 5 & 63) / 63.0f * k; b = (c & 31) / 31.0f * k;
            }
            if (w < 1) {
                float k = 1 - w;
                uint16_t c = night[i];
                r += (c >> 11) / 31.0f * k; g += (c >> 5 & 63) / 63.0f * k; b += (c & 31) / 31.0f * k;
            }
            float rim = (1 - nz) * (1 - nz) * (.10f + .60f * smooth(-.25f, .4f, dot));   /* air near the edge */
            float dusk = w * (1 - w) * .5f;                                               /* warm twilight */
            *o = pack(r + .30f * rim + dusk * .55f, g + .58f * rim + dusk * .22f, b + rim);
        }
    }
    /* a few stars, never inside the glow */
    static const uint8_t STARS[][3] = { {9,52,14},{31,68,22},{52,57,10},{72,5,16},{101,4,9},{168,5,20},{196,60,12},
                                        {228,49,24},{212,75,10},{14,84,12},{231,92,15},{150,54,8},{88,55,9},{5,5,12},{236,8,10} };
    for (size_t i = 0; i < sizeof(STARS) / sizeof(STARS[0]); i++) {
        uint16_t *p = s_px + STARS[i][1] * W + STARS[i][0];
        if (!*p) *p = pack(STARS[i][2] / 31.0f, STARS[i][2] / 31.0f, STARS[i][2] / 28.0f);
    }
    double lat, lon;                    /* small dot: where you are */
    settings_place(&lat, &lon);
    float dl = ((float)lon - LON0) * RAD, la = (float)lat * RAD, p = LAT0 * RAD;
    int hx = (int)(CX + R * cosf(la) * sinf(dl)), hy = (int)(CY - R * (sinf(la) * cosf(p) - cosf(la) * cosf(dl) * sinf(p)));
    bool front = sinf(la) * sinf(p) + cosf(la) * cosf(p) * cosf(dl) > .05f;       /* not behind the globe */
    for (int j = -2; front && j <= 2; j++)
        for (int i = -2; i <= 2; i++) {
            if (hx + i < 0 || hx + i >= W || hy + j < 0 || hy + j >= H) continue;
            int d = i * i + j * j;
            if (d <= 1) s_px[(hy + j) * W + hx + i] = pack(1, .35f, .25f);
            else if (d <= 4) s_px[(hy + j) * W + hx + i] = pack(1, 1, 1);
        }
    s_lit = utc;
}

/* ------------------------------------------------------------------ */
static void bubble(lv_obj_t *o)
{
    lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *text(const lv_font_t *f, uint32_t c, lv_align_t al, int x, int y, lv_text_align_t ta)
{
    lv_obj_t *l = lv_label_create(s_root);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(c), 0);
    lv_obj_set_style_text_align(l, ta, 0);
    lv_label_set_text(l, "");
    lv_obj_align(l, al, x, y);
    bubble(l);
    return l;
}

static void on_delete(lv_event_t *ev)
{
    heap_caps_free(s_px);
    s_px = NULL;
    s_root = NULL;
}

lv_obj_t *face_earth_create(lv_obj_t *parent)
{
    s_last_min = s_last_day = -1;
    s_lit = 0;
    s_root = lv_obj_create(parent);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, W, H);
    lv_obj_set_style_bg_color(s_root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    bubble(s_root);
    lv_obj_add_event_cb(s_root, on_delete, LV_EVENT_DELETE, NULL);

    s_px = heap_caps_calloc(W * H, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_px) {                                                      /* otherwise: time on black */
        s_dsc = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
                                              .w = W, .h = H, .stride = W * 2 },
                                  .data_size = W * H * 2, .data = (const uint8_t *)s_px };
        s_img = lv_image_create(s_root);
        lv_image_set_src(s_img, &s_dsc);
        bubble(s_img);
    }
    s_time = text(&font_num_44, 0xFFFFFF, LV_ALIGN_TOP_MID, 0, 6, LV_TEXT_ALIGN_CENTER);
    s_day = text(&font_text_16, 0xA9BBD6, LV_ALIGN_TOP_LEFT, 8, 8, LV_TEXT_ALIGN_LEFT);
    s_stat = text(&font_text_16, 0xA9BBD6, LV_ALIGN_TOP_RIGHT, -8, 8, LV_TEXT_ALIGN_RIGHT);
    s_notif = text(&font_text_16, 0xFFC977, LV_ALIGN_TOP_RIGHT, -8, 28, LV_TEXT_ALIGN_RIGHT);
    return s_root;
}

void face_earth_set_time(const struct tm *tm, time_t utc, bool force)
{
    static const char *const JOURS[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    if (!s_root) return;
    if (force || tm->tm_min != s_last_min) {
        lv_label_set_text_fmt(s_time, "%02d:%02d", tm->tm_hour, tm->tm_min);
        s_last_min = tm->tm_min;
    }
    if (force || tm->tm_mday != s_last_day) {
        lv_label_set_text_fmt(s_day, "%s\n%d", _(JOURS[tm->tm_wday % 7]), tm->tm_mday);
        s_last_day = tm->tm_mday;
    }
    if (s_px && (!s_lit || llabs((long long)utc - s_lit) >= LIGHT_PERIOD_S)) {
        light_up(utc);
        lv_obj_invalidate(s_img);
    }
}

void face_earth_set_status(int pct, bool charging, bool linked, int notifs)
{
    if (!s_root) return;
    lv_label_set_text_fmt(s_stat, "%s%d%%", charging ? LV_SYMBOL_CHARGE : "", pct);
    lv_obj_set_style_text_color(s_stat, lv_color_hex(pct <= 15 && !charging ? 0xFF6B5E : linked ? 0xA9BBD6 : 0x66728A), 0);
    if (notifs > 0) lv_label_set_text_fmt(s_notif, LV_SYMBOL_BELL "%d", notifs);
    else lv_label_set_text(s_notif, "");
}
