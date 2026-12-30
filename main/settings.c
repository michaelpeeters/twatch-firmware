#include "settings.h"
#include "profile.h"
#include "nvs.h"
#include "esp_log.h"

static const char *TAG = "settings";
static settings_t s_set = {
    .brightness = 120,
    .screen_timeout_s = PROFILE_SCREEN_TMO_S,
    .vibrate = PROFILE_VIBRATE,
    .sound = PROFILE_SOUND,
    .step_count = PROFILE_STEP_COUNT,
    .wrist_wake = PROFILE_WRIST_WAKE,
    .ble_enabled = true,
    .tz_offset_min = 60,      /* Europe/Paris hiver, corrigé par le CTS */
    .watchface = PROFILE_FACE,
    .notif_wake = PROFILE_NOTIF_WAKE,
    .tap_wake = PROFILE_TAP_WAKE,
    .lang = 1,                /* English */
    .wrist_sens = PROFILE_WRIST_SENS,
    .glance = PROFILE_GLANCE,
    .glance_s = PROFILE_GLANCE_S,
    .place = { .lat10 = PLACE_NONE },
};

/* new profile revision: its values replace the saved ones, once */
static void profile_apply(void)
{
    nvs_handle_t h;
    uint8_t rev = 0;
    if (nvs_open("tw", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_get_u8(h, "prof", &rev);
    if (rev < PROFILE_REV) {
        s_set.watchface = PROFILE_FACE;
        s_set.sound = PROFILE_SOUND;
        s_set.vibrate = PROFILE_VIBRATE;
        s_set.notif_wake = PROFILE_NOTIF_WAKE;
        s_set.step_count = PROFILE_STEP_COUNT;
        s_set.wrist_wake = PROFILE_WRIST_WAKE;
        s_set.wrist_sens = PROFILE_WRIST_SENS;
        s_set.glance = PROFILE_GLANCE;
        s_set.glance_s = PROFILE_GLANCE_S;
        s_set.screen_timeout_s = PROFILE_SCREEN_TMO_S;
        s_set.tap_wake = PROFILE_TAP_WAKE;
        settings_save();
        nvs_set_u8(h, "prof", PROFILE_REV);
        nvs_commit(h);
        ESP_LOGI(TAG, "profile rev %d applied (was %d)", PROFILE_REV, rev);
    }
    nvs_close(h);
}

void settings_load(void)
{
    nvs_handle_t h;
    if (nvs_open("tw", NVS_READONLY, &h) != ESP_OK) { profile_apply(); return; }
    uint8_t u8; int16_t i16;
    if (nvs_get_u8(h, "bright", &u8) == ESP_OK) s_set.brightness = u8 < BRIGHT_MIN ? BRIGHT_MIN : u8;
    if (nvs_get_u8(h, "brauto", &u8) == ESP_OK) s_set.bright_auto = u8;
    if (nvs_get_u8(h, "tmo", &u8) == ESP_OK && u8 >= 5 && u8 <= 60) s_set.screen_timeout_s = u8;
    if (nvs_get_u8(h, "vib", &u8) == ESP_OK) s_set.vibrate = u8;
    if (nvs_get_u8(h, "bt", &u8) == ESP_OK) s_set.ble_enabled = u8;
    if (nvs_get_i16(h, "tz", &i16) == ESP_OK) s_set.tz_offset_min = i16;
    if (nvs_get_u8(h, "face", &u8) == ESP_OK && u8 <= 14) s_set.watchface = u8;
    if (nvs_get_u8(h, "nwake", &u8) == ESP_OK) s_set.notif_wake = u8;
    if (nvs_get_u8(h, "sound", &u8) == ESP_OK) s_set.sound = u8;
    if (nvs_get_u8(h, "dnd", &u8) == ESP_OK) s_set.dnd = u8;
    if (nvs_get_u8(h, "saver", &u8) == ESP_OK) s_set.saver = u8 && s_set.dnd;
    if (nvs_get_u8(h, "lang", &u8) == ESP_OK && u8 <= 2) s_set.lang = u8;
    if (nvs_get_u8(h, "tap", &u8) == ESP_OK) s_set.tap_wake = u8;
    if (nvs_get_u8(h, "steps", &u8) == ESP_OK) s_set.step_count = u8;
    if (nvs_get_u8(h, "wrist", &u8) == ESP_OK) s_set.wrist_wake = u8;
    if (nvs_get_u8(h, "wsens", &u8) == ESP_OK && u8 <= 2) s_set.wrist_sens = u8;
    if (nvs_get_u8(h, "glance", &u8) == ESP_OK) s_set.glance = u8;
    if (nvs_get_u8(h, "gdur", &u8) == ESP_OK && u8 >= 2 && u8 <= 15) s_set.glance_s = u8;
    int16_t la, lo, zo;
    if (nvs_get_i16(h, "plat", &la) == ESP_OK && nvs_get_i16(h, "plon", &lo) == ESP_OK && nvs_get_i16(h, "pzone", &zo) == ESP_OK)
        s_set.place = (place_t){ la, lo, zo };
    nvs_close(h);
    profile_apply();
    ESP_LOGI(TAG, "lum=%u veille=%us vib=%d bt=%d tz=%+d min", s_set.brightness,
             s_set.screen_timeout_s, s_set.vibrate, s_set.ble_enabled, s_set.tz_offset_min);
}

void settings_save(void)
{
    nvs_handle_t h;
    if (nvs_open("tw", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, "bright", s_set.brightness);
    nvs_set_u8(h, "brauto", s_set.bright_auto);
    nvs_set_u8(h, "tmo", s_set.screen_timeout_s);
    nvs_set_u8(h, "vib", s_set.vibrate);
    nvs_set_u8(h, "bt", s_set.ble_enabled);
    nvs_set_i16(h, "tz", s_set.tz_offset_min);
    nvs_set_u8(h, "face", s_set.watchface);
    nvs_set_u8(h, "nwake", s_set.notif_wake);
    nvs_set_u8(h, "sound", s_set.sound);
    nvs_set_u8(h, "dnd", s_set.dnd);
    nvs_set_u8(h, "saver", s_set.saver);
    nvs_set_u8(h, "lang", s_set.lang);
    nvs_set_u8(h, "tap", s_set.tap_wake);
    nvs_set_u8(h, "steps", s_set.step_count);
    nvs_set_u8(h, "wrist", s_set.wrist_wake);
    nvs_set_u8(h, "wsens", s_set.wrist_sens);
    nvs_set_u8(h, "glance", s_set.glance);
    nvs_set_u8(h, "gdur", s_set.glance_s);
    if (s_set.place.lat10 != PLACE_NONE) {
        nvs_set_i16(h, "plat", s_set.place.lat10);
        nvs_set_i16(h, "plon", s_set.place.lon10);
        nvs_set_i16(h, "pzone", s_set.place.zone);
    }
    nvs_commit(h);
    nvs_close(h);
}

settings_t *settings_get(void) { return &s_set; }

void settings_place(double *lat, double *lon) { place_now(&s_set.place, time(NULL), s_set.tz_offset_min, lat, lon); }
