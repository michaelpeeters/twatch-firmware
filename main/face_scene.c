/* face_scene.c — see face_scene.h */
#include "face_scene.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "daylight.h"
#include "fonts/fonts.h"
#include "i18n.h"
#include "settings.h"
#include "sky_calc.h"
#include "wclock.h"

#define W 240
#define H 240
#define WALK "\xEF\x95\x94"
#define PAINT_PERIOD_S 300              /* the sun moves a degree in 4 minutes */

typedef struct { float r, g, b; } col_t;

static scene_t s_kind;
static lv_obj_t *s_root, *s_img, *s_time, *s_date, *s_steps, *s_batt, *s_notif;
static uint16_t *s_px;
static lv_image_dsc_t s_dsc;
static time_t s_painted;
static int s_min = -1, s_day = -1;
static int8_t s_tube[4];

/* ------------------------------------------------------------------ */
/* Colours                                                              */
/* ------------------------------------------------------------------ */
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float smooth(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline col_t rgb(uint32_t c) { return (col_t){ (c >> 16) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f }; }
static inline col_t mix(col_t a, col_t b, float k)
{
    return (col_t){ a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k };
}

static inline col_t add(col_t a, col_t b, float k) { return (col_t){ a.r + b.r * k, a.g + b.g * k, a.b + b.b * k }; }

/* 16-bit colour with ordered dither: no bands in a soft sky */
static inline void put_px(int x, int y, col_t c)
{
    static const uint8_t D[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    float d = (D[y & 3][x & 3] + 0.5f) / 16;
    int r = (int)(clampf(c.r, 0, 1) * 31 + d), g = (int)(clampf(c.g, 0, 1) * 63 + d), b = (int)(clampf(c.b, 0, 1) * 31 + d);
    s_px[y * W + x] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b));
}

static inline uint32_t hash(uint32_t n) { n = (n ^ 61) ^ (n >> 16); n *= 9; n ^= n >> 4; n *= 0x27d4eb2d; return n ^ n >> 15; }

/* ------------------------------------------------------------------ */
/* Sky: sun and moon in their real place, looking south                 */
/* ------------------------------------------------------------------ */
#define HORIZON 132

static void sky_place(float alt, float az, float *x, float *y)
{
    *x = 120 + (az - 180) * 0.86f;                     /* 40 to 320 degrees: every sunrise of the year fits */
    *y = HORIZON - 14 - alt * 1.6f;                    /* 62 degrees, the midsummer sun, just below the edge */
}

static float ridge(int layer, int x)
{
    static const float B[3] = { 106, 117, 129 }, A[3] = { 9, 7, 4 }, F[3] = { .021f, .030f, .024f }, P[3] = { .6f, 2.4f, 4.4f };
    return B[layer] - A[layer] * (sinf(x * F[layer] + P[layer]) + .45f * sinf(x * F[layer] * 2.7f + P[layer] * 3) +
                                  .18f * sinf(x * F[layer] * 7.1f + P[layer]));
}

static void paint_sky(time_t utc)
{
    static const struct { float alt; uint32_t top, low; } K[] = {       /* height of the sun: colour above and at the horizon */
        { -16, 0x04070F, 0x0B1424 }, { -8, 0x0B1430, 0x33304E }, { -3, 0x1B2B52, 0x9A5A50 },
        { 2, 0x2E4A74, 0xCB8A58 }, { 10, 0x3A648C, 0xC4AE8E }, { 24, 0x35658F, 0x8FB0BF } };
    double lat, lon;
    settings_place(&lat, &lon);
    float sa, sz, ma, mz, sx, sy, mx, my;
    sky_look(sky_sun_lon(utc), utc, lat, lon, &sa, &sz);
    sky_look(sky_moon_lon(utc), utc, lat, lon, &ma, &mz);
    sky_place(sa, sz, &sx, &sy);
    sky_place(ma, mz, &mx, &my);
    int n = sizeof K / sizeof K[0], i = 0;
    while (i < n - 2 && sa > K[i + 1].alt) i++;
    float k = clampf((sa - K[i].alt) / (K[i + 1].alt - K[i].alt), 0, 1);
    col_t top = mix(rgb(K[i].top), rgb(K[i + 1].top), k), low = mix(rgb(K[i].low), rgb(K[i + 1].low), k);
    float day = smooth(-8, 12, sa), night = 1 - smooth(-14, -4, sa);
    float glow = smooth(-12, -1, sa), phase = (float)(sky_moon_phase(utc) * SKY_RAD), lit = cosf(phase);
    const col_t warm = rgb(0xE9A45E), disc = mix(rgb(0xF0B070), rgb(0xF4E6BE), smooth(0, 15, sa)), pale = rgb(0xD9DACB);

    EXT_RAM_BSS_ATTR static float hill[3][W];
    for (int j = 0; j < 3; j++)
        for (int x = 0; x < W; x++) hill[j][x] = ridge(j, x);
    for (int y = 0; y < H; y++) {
        const col_t air = mix(top, low, powf(clampf(y / 122.f, 0, 1), 1.7f));
        for (int x = 0; x < W; x++) {
            int l = -1;                                    /* nearest hill in front of this point */
            for (int j = 2; j >= 0 && l < 0; j--)
                if (y >= hill[j][x]) l = j;
            col_t c = air;
            if (l < 0) {
                float dx = x - sx, dy = y - sy, d = sqrtf(dx * dx + dy * dy);
                if (glow > 0 && d < 200) c = add(c, warm, glow * .55f * expf(-d / 34));
                if (d < 12) c = mix(c, disc, 1 - smooth(10, 12, d));
                float ex = x - mx, ey = y - my, e = sqrtf(ex * ex + ey * ey);
                if (e < 12) {
                    /* the lit half looks at the sun: right while growing, left while shrinking */
                    float h = sqrtf(121 - ey * ey > 0 ? 121 - ey * ey : 0), u = phase < 3.14159f ? ex : -ex;
                    float on = smooth(-1, 1, u - lit * h) * (1 - smooth(10, 11.5f, e));
                    float spot = .10f * sinf(ex * .7f + 1) * sinf(ey * .6f + 2);
                    c = mix(c, pale, on * (.92f - .5f * day - (spot > 0 ? spot * 2 : 0)));
                    c = mix(c, pale, night * .05f * (1 - smooth(10, 11.5f, e)));
                } else {
                    c = add(c, pale, night > 0 && e < 80 ? night * (1 - lit) * .10f * expf(-(e - 12) / 12) : 0);
                    uint32_t q = hash(y * W + x);
                    if (night > 0 && q % 397 == 0 && y < 104) c = add(c, pale, night * (.18f + (q >> 12 & 7) * .07f));
                }
            } else {
                /* further hills take the colour of the air; the nearest is the ground for the time */
                static const float AIR[3] = { .52f, .27f, .07f };
                col_t earth = mix(rgb(0x05070A), rgb(0x1E2B28), day);
                float down = (y - hill[l][x]) / 90;
                c = mix(earth, low, AIR[l] * (1 - clampf(down, 0, 1)) * (.45f + .55f * day));
            }
            put_px(x, y, c);
        }
    }
    /* a few lit windows on the second hill after dark */
    static const uint8_t WIN[][2] = { { 38, 7 }, { 43, 9 }, { 47, 6 }, { 152, 8 }, { 157, 6 }, { 196, 9 } };
    if (night > .3f)
        for (size_t w = 0; w < sizeof WIN / sizeof WIN[0]; w++)
            for (int p = 0; p < 4; p++) {
                int x = WIN[w][0] + (p & 1), y = (int)ridge(1, WIN[w][0]) + WIN[w][1] + (p >> 1);
                if (y < ridge(2, x)) put_px(x, y, mix(rgb(0x20180E), rgb(0xD9A04E), night));
            }
}

/* ------------------------------------------------------------------ */
/* Planets: seen from above, each with the trail it has just travelled  */
/* ------------------------------------------------------------------ */
#define DISC 65

static void paint_planets(time_t utc)
{
    static const struct { uint8_t r; float size; uint32_t c; } P[SKY_PLANETS] = {
        { 76, 2.6f, 0xA99B8C }, { 83, 3.7f, 0xD9BE86 }, { 90, 3.9f, 0x5F97C9 }, { 97, 3.1f, 0xC46A48 },
        { 105, 5.6f, 0xC9A382 }, { 112, 4.2f, 0xD6BF8C } };
    float a[SKY_PLANETS], px[SKY_PLANETS], py[SKY_PLANETS];
    for (int i = 0; i < SKY_PLANETS; i++) {
        a[i] = (float)(sky_planet_lon(i, utc) * SKY_RAD);
        px[i] = 119.5f + P[i].r * cosf(a[i]);
        py[i] = 119.5f - P[i].r * sinf(a[i]);
    }
    const col_t space = rgb(0x04060C), corona = rgb(0xE8A860), white = rgb(0xE8E4DA);
    EXT_RAM_BSS_ATTR static float rays[256];
    for (int i = 0; i < 256; i++) {
        float t = (i - 128) * 6.2831853f / 256;
        rays[i] = .35f + .65f * (.62f + .20f * sinf(3 * t + .7f) + .12f * sinf(7 * t + 2) + .06f * sinf(17 * t));
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = x - 119.5f, dy = 119.5f - y, r = sqrtf(dx * dx + dy * dy);
            if (r < DISC - 6) { s_px[y * W + x] = 0; continue; }
            col_t c = space;
            uint32_t q = hash(y * W + x);
            if (r > DISC + 12 && q % 331 == 0) c = add(c, white, .12f + (q >> 12 & 7) * .05f);
            if (r < DISC) c = rgb(0x000000);
            /* the corona, with uneven rays */
            float t = r < 114 ? atan2f(dy, dx) : 0;
            if (r < DISC) c = add(c, corona, .9f * expf((r - DISC) / 1.1f));
            else if (r < DISC + 30) c = add(c, corona, rays[(int)(t * 40.7436654f + 128) & 255] * expf(-(r - DISC) / 5.5f));
            for (int i = 0; i < SKY_PLANETS; i++) {
                float off = fabsf(r - P[i].r);
                if (off < 1.6f) {
                    float back = a[i] - t;                 /* they all turn anticlockwise: the trail is behind */
                    while (back < 0) back += 6.2831853f;
                    while (back >= 6.2831853f) back -= 6.2831853f;
                    float tail = clampf(1 - back / 1.9f, 0, 1);
                    c = add(c, mix(white, rgb(P[i].c), .8f), (1 - smooth(.3f, 1.6f, off)) * (.13f + .6f * tail * tail));
                }
            }
            for (int i = 0; i < SKY_PLANETS; i++) {
                float ex = x - px[i], ey = y - py[i], s = P[i].size, e = ex * ex + ey * ey;
                if (e > (s + 6) * (s + 6)) continue;
                e = sqrtf(e);
                /* light comes from the sun in the middle */
                float side = (ex * (119.5f - px[i]) + ey * (119.5f - py[i])) / (P[i].r * s);
                col_t b = mix(mix(rgb(P[i].c), space, .62f), rgb(P[i].c), smooth(-.5f, .5f, side));
                if (i == SKY_JUPITER) b = mix(b, rgb(0x7A5A44), .35f * smooth(.2f, .9f, sinf(ey * 1.9f)));
                if (i == SKY_SATURN) {
                    float ring = fabsf(sqrtf(ex * ex + ey * ey * 6.5f) - s * 1.75f);
                    c = mix(c, rgb(0xB9A57C), (1 - smooth(.4f, 1.5f, ring)) * (e < s * .8f && ey < 0 ? 0 : .95f));
                    e *= 1.25f;
                }
                c = mix(c, b, 1 - smooth(s - .7f, s + .5f, e));
            }
            put_px(x, y, c);
        }
}

/* ------------------------------------------------------------------ */
/* Number tubes: the distance to a thin wire gives the wire and its glow */
/* ------------------------------------------------------------------ */
#define TUBE_W 54
#define TUBE_Y 34
#define TUBE_H 156
static const uint8_t TUBE_X[4] = { 5, 61, 125, 181 };

/* wires in a 40 x 84 box, drawn through the points; the round ones get two more points on each stretch */
#define WIRE_MAX 72
static int wire(int d, float p[WIRE_MAX][2])
{
    static const int8_t ONE[] = { 11,16, 20,0, 20,84 }, FOUR[] = { 30,84, 30,0, 1,60, 40,60 }, SEVEN[] = { 1,1, 39,1, 15,84 };
    static const int8_t TWO[] = { 2,20, 5,9, 12,2, 21,0, 30,3, 36,10, 38,21, 35,33, 27,45, 14,62, 1,83, 39,83 };
    static const int8_t THREE[] = { 3,1, 37,1, 19,32, 28,35, 35,42, 38,54, 36,67, 30,77, 20,83, 10,81, 1,72 };
    static const int8_t FIVE[] = { 35,1, 8,1, 4,37, 13,32, 23,31, 32,36, 38,46, 38,60, 34,73, 25,82, 14,83, 6,80, 1,74 };
    static const int8_t SIX[] = { 28,1, 16,20, 6,39, 1,55, 3,69, 10,80, 20,84, 30,80, 37,69, 39,57, 36,44, 29,35, 20,32, 11,35, 4,44 };
    static const int8_t EIGHT[] = { 20,38, 10,34, 5,26, 4,18, 7,8, 14,1, 20,0, 26,1, 33,8, 36,18, 35,26, 30,34, 20,38, 9,43, 2,53, 1,63, 4,74, 11,82, 20,84,
                                    29,82, 36,74, 39,63, 38,53, 31,43, 20,38 };
    static const int8_t ZERO[] = { 20,0, 11,3, 5,12, 2,26, 1,42, 2,58, 5,72, 11,81, 20,84, 29,81, 35,72, 38,58, 39,42, 38,26, 35,12, 29,3, 20,0 };
    static const struct { const int8_t *p; int n; } G[10] = {
        { ZERO, sizeof ZERO }, { ONE, sizeof ONE }, { TWO, sizeof TWO }, { THREE, sizeof THREE }, { FOUR, sizeof FOUR },
        { FIVE, sizeof FIVE }, { SIX, sizeof SIX }, { SEVEN, sizeof SEVEN }, { EIGHT, sizeof EIGHT }, { SIX, sizeof SIX } };
    int n = G[d].n / 2, k = 0;
    const int8_t *g = G[d].p;
    for (int i = 0; i < n; i++) {
        /* a corner stays a corner: only bend between points that turn gently */
        bool bend = d != 1 && d != 4 && d != 7 && i > 0 && i + 2 < n && k + 4 < WIRE_MAX;
        for (int j = 0; j < (bend ? 3 : 1); j++) {
            float t = j / 3.f, v[2];
            for (int c = 0; c < 2; c++) {
                float a = g[2 * i + c];
                if (j) {
                    float o = g[2 * i - 2 + c], b = g[2 * i + 2 + c], e = g[2 * i + 4 + c];
                    a = .5f * (2 * a + (b - o) * t + (2 * o - 5 * a + 4 * b - e) * t * t + (3 * a - o - 3 * b + e) * t * t * t);
                }
                v[c] = a;
            }
            p[k][0] = d == 9 ? 40 - v[0] : v[0];                    /* a 9 is a 6 upside down */
            p[k++][1] = d == 9 ? 84 - v[1] : v[1];
        }
    }
    return k;
}

/* distance to the wire for each pixel of a tube, up to REACH; each stretch only visits the pixels near it */
#define REACH 18
static void wire_field(float *f, float p[WIRE_MAX][2], int n, int reach)
{
    for (int i = 0; i < TUBE_W * TUBE_H; i++) f[i] = (float)(reach * reach);
    for (int i = 0; i + 1 < n; i++) {
        float ax = p[i][0] + 7, ay = p[i][1] + 40, bx = p[i + 1][0] + 7 - ax, by = p[i + 1][1] + 40 - ay;
        float inv = 1 / (bx * bx + by * by + 1e-6f);
        int x0 = (int)fminf(ax, ax + bx) - reach, x1 = (int)fmaxf(ax, ax + bx) + reach + 1;
        int y0 = (int)fminf(ay, ay + by) - reach, y1 = (int)fmaxf(ay, ay + by) + reach + 1;
        if (x0 < 0) x0 = 0;
        if (x1 > TUBE_W - 1) x1 = TUBE_W - 1;
        if (y0 < 0) y0 = 0;
        if (y1 > TUBE_H - 1) y1 = TUBE_H - 1;
        for (int y = y0; y <= y1; y++) {
            float *o = f + y * TUBE_W, dy = y - ay;
            for (int x = x0; x <= x1; x++) {
                float dx = x - ax, t = clampf((dx * bx + dy * by) * inv, 0, 1);
                float ex = dx - t * bx, ey = dy - t * by, d = ex * ex + ey * ey;
                if (d < o[x]) o[x] = d;
            }
        }
    }
}

static col_t bench(int x, int y)
{
    col_t c = mix(rgb(0x16100C), rgb(0x080605), y / 240.f);
    if (y >= 190 && y < 204) c = mix(rgb(0x6A4E2C), rgb(0x2A1D10), fabsf(y - 194.f) / 9);     /* brass strip */
    float m = hypotf(x - 120, y - 112);
    return add(c, rgb(0x8A3E12), .16f * expf(-m * m / 9000));
}

static void paint_tube(int i, int digit)
{
    static float p[WIRE_MAX][2], q[WIRE_MAX][2];
    int n = wire(digit, p), m = wire(digit == 8 ? 3 : 8, q);
    float *lit = heap_caps_malloc(2 * TUBE_W * TUBE_H * sizeof(float), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!lit) return;
    float *unlit = lit + TUBE_W * TUBE_H;
    wire_field(lit, p, n, REACH);
    wire_field(unlit, q, m, 2);
    const float cx = TUBE_X[i] + TUBE_W / 2.f, r = TUBE_W / 2.f - 1;
    const col_t core = rgb(0xFFD9A0), neon = rgb(0xF07A26), far = rgb(0x8C2F0A);
    for (int y = TUBE_Y; y < TUBE_Y + TUBE_H; y++)
        for (int x = TUBE_X[i]; x < TUBE_X[i] + TUBE_W; x++) {
            float dx = x + .5f - cx, top = TUBE_Y + r, dy = y < top ? top - y : 0;
            float e = sqrtf(dx * dx + dy * dy) - r;            /* outside the glass > 0 */
            col_t c = bench(x, y);
            if (e < 0) {
                int k = (y - TUBE_Y) * TUBE_W + x - TUBE_X[i];
                c = mix(c, rgb(0x120A07), .8f);
                if (((x + y) % 6 == 0 || (x - y + 240) % 6 == 0) && e < -3) c = add(c, rgb(0x3A2A20), .35f);   /* mesh */
                if (unlit[k] < 1.7f) c = add(c, rgb(0x4A3428), .5f * (1 - smooth(.4f, 1.3f, sqrtf(unlit[k]))));  /* unlit wire */
                float d = sqrtf(lit[k]), g = expf(-d / 3.2f);
                if (d < REACH) c = add(c, far, .95f * (1 - d / REACH) * (1 - d / REACH));
                c = add(c, neon, .95f * g);
                if (d < 2.6f) c = mix(c, core, 1 - smooth(1.2f, 2.6f, d));
                c = add(c, rgb(0xB9C4CC), .20f * smooth(-4, -.5f, e));                                         /* rim of the glass */
                if (dx < -r * .55f && dx > -r * .72f && y > TUBE_Y + 24 && y < TUBE_Y + 120) c = add(c, rgb(0xFFFFFF), .06f);
            }
            put_px(x, y, c);
        }
    heap_caps_free(lit);
    s_tube[i] = (int8_t)digit;
}

static void paint_bench(void)
{
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            col_t c = bench(x, y);
            for (int k = 0; k < 2; k++) {                      /* the colon: two small neon lamps */
                float d = hypotf(x - 119.5f, y - (98 + k * 34));
                if (d < 16 && x > 114 && x < 125) {
                    c = add(c, rgb(0xF07A26), .8f * expf(-d / 3));
                    c = mix(c, rgb(0xFFD9A0), 1 - smooth(1.6f, 3, d));
                }
            }
            put_px(x, y, c);
        }
    memset(s_tube, -1, sizeof s_tube);
}

/* ------------------------------------------------------------------ */
/* Labels                                                               */
/* ------------------------------------------------------------------ */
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

static void on_delete(lv_event_t *ev)
{
    heap_caps_free(s_px);
    s_px = NULL;
    s_root = NULL;
}

lv_obj_t *face_scene_create(lv_obj_t *parent, scene_t kind)
{
    s_kind = kind < SCENE_N ? kind : SCENE_SKY;
    s_min = s_day = -1;
    s_painted = 0;
    s_time = s_img = NULL;
    s_root = lv_obj_create(parent);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, W, H);
    lv_obj_set_style_bg_color(s_root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    bubble(s_root);
    lv_obj_add_event_cb(s_root, on_delete, LV_EVENT_DELETE, NULL);
    s_px = heap_caps_calloc(W * H, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_px) {
        s_dsc = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
                                              .w = W, .h = H, .stride = W * 2 },
                                  .data_size = W * H * 2, .data = (const uint8_t *)s_px };
        s_img = lv_image_create(s_root);
        lv_image_set_src(s_img, &s_dsc);
        bubble(s_img);
        if (s_kind == SCENE_NIXIE) paint_bench();
    }
    if (s_kind == SCENE_SKY) {
        s_date  = text(&font_title_20, 0xE4E2DA, LV_ALIGN_TOP_LEFT, 10, 146);
        s_notif = text(&font_title_20, 0xE2B469, LV_ALIGN_TOP_RIGHT, -10, 146);
        s_time  = text(&font_time_72, 0xF2F0EA, LV_ALIGN_TOP_MID, 0, 174);
        s_steps = text(&font_text_16, 0xE4E2DA, LV_ALIGN_TOP_LEFT, 8, 6);
        s_batt  = text(&font_text_16, 0xE4E2DA, LV_ALIGN_TOP_RIGHT, -8, 6);
    } else if (s_kind == SCENE_PLANETS) {
        s_time  = text(&font_num_44, 0xF2EEE4, LV_ALIGN_CENTER, 0, -6);
        s_date  = text(&font_text_16, 0xC9BFAE, LV_ALIGN_CENTER, 0, 28);
        s_steps = text(&font_text_16, 0xA8AEBB, LV_ALIGN_TOP_LEFT, 4, 2);
        s_batt  = text(&font_text_16, 0xA8AEBB, LV_ALIGN_TOP_RIGHT, -4, 2);
        s_notif = text(&font_text_16, 0xE2B469, LV_ALIGN_BOTTOM_LEFT, 4, -2);
    } else {
        s_date  = text(&font_cond_24, 0xC2A583, LV_ALIGN_TOP_LEFT, 10, 0);
        s_batt  = text(&font_cond_24, 0xC2A583, LV_ALIGN_TOP_RIGHT, -10, 0);
        s_steps = text(&font_cond_24, 0xC2A583, LV_ALIGN_BOTTOM_LEFT, 10, -2);
        s_notif = text(&font_cond_24, 0xE0954A, LV_ALIGN_BOTTOM_RIGHT, -10, -2);
        if (!s_px) s_time = text(&font_time_72, 0xF07A26, LV_ALIGN_CENTER, 0, 0);
    }
    return s_root;
}

/* ------------------------------------------------------------------ */
/* Values                                                               */
/* ------------------------------------------------------------------ */
static void upper(char *s)                       /* the condensed font has capitals with accents */
{
    for (char *p = s; *p; p++) {
        if (*p >= 'a' && *p <= 'z') *p -= 32;
        else if ((unsigned char)*p == 0xC3 && (unsigned char)p[1] >= 0xA0) { p++; *p -= 32; }
    }
}

void face_scene_set_time(const struct tm *tm, time_t utc, bool force)
{
    static const char *const JOURS[] = { N_("dim."), N_("lun."), N_("mar."), N_("mer."), N_("jeu."), N_("ven."), N_("sam.") };
    static const char *const MOIS[] = { N_("janv."), N_("févr."), N_("mars"), N_("avr."), N_("mai"), N_("juin"),
                                        N_("juil."), N_("août"), N_("sept."), N_("oct."), N_("nov."), N_("déc.") };
    if (!s_root) return;
    if (force || tm->tm_min != s_min) {
        s_min = tm->tm_min;
        if (s_time) lv_label_set_text_fmt(s_time, "%02d:%02d", tm->tm_hour, tm->tm_min);
        if (s_kind == SCENE_NIXIE && s_px) {
            const int d[4] = { tm->tm_hour / 10, tm->tm_hour % 10, tm->tm_min / 10, tm->tm_min % 10 };
            for (int i = 0; i < 4; i++) {
                if (s_tube[i] == d[i]) continue;
                paint_tube(i, d[i]);
                lv_area_t a;
                lv_obj_get_coords(s_img, &a);
                a.x1 += TUBE_X[i]; a.x2 = a.x1 + TUBE_W - 1;
                a.y1 += TUBE_Y;    a.y2 = a.y1 + TUBE_H - 1;
                lv_obj_invalidate_area(s_img, &a);
            }
        }
    }
    if (force || tm->tm_yday != s_day) {
        char b[40];
        s_day = tm->tm_yday;
        snprintf(b, sizeof b, "%s %d %s", _(JOURS[tm->tm_wday % 7]), tm->tm_mday, _(MOIS[tm->tm_mon % 12]));
        if (s_kind == SCENE_NIXIE) upper(b);
        lv_label_set_text(s_date, b);
    }
    if (s_px && s_kind != SCENE_NIXIE &&
        (!s_painted || llabs((long long)utc - s_painted) >= (s_kind == SCENE_SKY ? PAINT_PERIOD_S : 6 * 3600))) {
        if (s_kind == SCENE_SKY) paint_sky(utc);
        else paint_planets(utc);
        s_painted = utc;
        lv_obj_invalidate(s_img);
    }
}

void face_scene_set_status(int pct, bool charging, bool linked, int notifs)
{
    if (!s_root) return;
    char b[40];
    snprintf(b, sizeof b, "%s%s%d%%", linked ? LV_SYMBOL_BLUETOOTH " " : "", charging ? LV_SYMBOL_CHARGE " " : "", pct);
    if (s_kind == SCENE_PLANETS) snprintf(b, sizeof b, "%s%d%%", charging ? LV_SYMBOL_CHARGE : "", pct);
    lv_label_set_text(s_batt, b);
    if (!notifs) b[0] = 0;
    else snprintf(b, sizeof b, notifs > 99 ? LV_SYMBOL_BELL " 99+" : LV_SYMBOL_BELL " %d", notifs);
    lv_label_set_text(s_notif, b);
}

void face_scene_set_steps(long steps)
{
    if (!s_root) return;
    char b[24] = "";
    if (steps >= 0) snprintf(b, sizeof b, s_kind == SCENE_PLANETS ? "%ld" : WALK " %ld", steps);
    lv_label_set_text(s_steps, b);
}
