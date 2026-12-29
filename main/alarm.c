/* alarm.c — see alarm.h */
#include "alarm.h"
#include <sys/time.h>
#include "app.h"
#include "power.h"
#include "wclock.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "alarm";
extern const app_t app_alarm;

#define PHONE_MAX   10
#define LATE_S      600                 /* clock moved forward: still ring if not later than this */
#define BUZZ_US     2500000
#define RING_US     (90LL * 1000000)    /* unanswered: snoozes by itself */
#define SNOOZE_MAX  3                   /* unanswered rings, then it gives up */

static alarm_t s_a[1 + PHONE_MAX] = { { .h = 7, .m = 0, .rep = ALARM_ONCE } };   /* 0 = the watch's own */
static int     s_n = 1;
static int64_t s_next, s_snooze, s_rung, s_last;       /* local time, s */
static int     s_which, s_unanswered;
static bool    s_ring;
static int64_t s_ring_us, s_buzz_us;

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static alarm_t s_in[PHONE_MAX];         /* list received, waiting for the app task */
static volatile int s_in_n = -1;

static int64_t local_now(uint32_t *ms)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (ms) *ms = (uint32_t)(tv.tv_usec / 1000);
    return (int64_t)tv.tv_sec + wclock_tz_offset_min() * 60;
}

static void save(void)
{
    nvs_handle_t h;
    if (nvs_open("alarm", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_blob(h, "list", s_a, (size_t)s_n * sizeof s_a[0]);
    nvs_commit(h);
    nvs_close(h);
}

static void plan(void)
{
    int64_t now = local_now(NULL);
    /* the clock is corrected by a second now and then: do not ring twice */
    if (s_rung > now && s_rung - now < 120) now = s_rung;
    s_next = alarm_next(s_a, s_n, now, &s_which);
    if (s_next) ESP_LOGI(TAG, "next in %lld min", (long long)(s_next - now) / 60);
}

void alarm_init(void)
{
    nvs_handle_t h;
    if (nvs_open("alarm", NVS_READONLY, &h) == ESP_OK) {
        size_t n = sizeof s_a;
        if (nvs_get_blob(h, "list", s_a, &n) == ESP_OK && n >= sizeof s_a[0]) s_n = (int)(n / sizeof s_a[0]);
        nvs_close(h);
    }
    plan();
}

alarm_t *alarm_own(void) { return &s_a[0]; }

void alarm_changed(void)
{
    s_a[0].rang = 0;
    s_snooze = 0;
    save();
    plan();
}

int64_t alarm_next_ring(bool *from_phone)
{
    if (from_phone) *from_phone = s_next && s_which > 0;
    return s_next;
}

bool    alarm_ringing(void) { return s_ring; }
int64_t alarm_snoozed_until(void) { return s_snooze; }

static void snooze(bool by_hand)
{
    if (!s_ring) return;
    s_ring = false;
    s_unanswered = by_hand ? 0 : s_unanswered + 1;
    s_snooze = s_unanswered >= SNOOZE_MAX ? 0 : local_now(NULL) + ALARM_SNOOZE_MIN * 60;
    ESP_LOGI(TAG, "%s", s_snooze ? "snoozed" : "gave up");
}

void alarm_snooze(void) { snooze(true); }

void alarm_stop(void)
{
    s_ring = false;
    s_snooze = 0;
    s_unanswered = 0;
}

static void ring(void)
{
    s_ring = true;
    s_snooze = 0;
    s_ring_us = esp_timer_get_time();
    s_buzz_us = 0;
    ESP_LOGI(TAG, "ringing");
    app_post_event(&app_alarm, 1);
}

static void take_phone_list(void)
{
    alarm_t in[PHONE_MAX];
    portENTER_CRITICAL(&s_mux);
    int n = s_in_n;
    if (n > 0) memcpy(in, s_in, (size_t)n * sizeof in[0]);
    s_in_n = -1;
    portEXIT_CRITICAL(&s_mux);
    if (n < 0) return;
    alarm_merge(in, n, s_a + 1, s_n - 1);
    if (n == s_n - 1 && !memcmp(in, s_a + 1, (size_t)n * sizeof in[0])) return;
    memcpy(s_a + 1, in, (size_t)n * sizeof in[0]);
    s_n = n + 1;
    ESP_LOGI(TAG, "%d from the phone", n);
    save();
    plan();
}

/* Summer time while the phone is away: only for a watch set to central Europe */
static void follow_summer_time(void)
{
    static int last;
    int off = eu_offset_min(time(NULL));
    if (last && off != last && wclock_tz_offset_min() == last) {
        ESP_LOGI(TAG, "summer time change: UTC%+d min", off);
        wclock_set_tz_offset_min(off);
    }
    last = off;
}

uint32_t alarm_tick(void)
{
    if (s_in_n >= 0) take_phone_list();
    if (!wclock_time_valid()) return 60000;
    int64_t us = esp_timer_get_time();
    if (s_ring) {
        if (us - s_ring_us > RING_US) {
            snooze(false);
            app_post_event(&app_alarm, 2);
        } else if (!s_buzz_us || us - s_buzz_us >= BUZZ_US) {
            s_buzz_us = us;
            power_vibrate(VIB_CALL);
            lv_display_trigger_activity(NULL);       /* the screen stays on */
        }
        return 250;
    }
    follow_summer_time();
    uint32_t ms;
    int64_t now = local_now(&ms);
    if (now < s_last - 5 || now > s_last + 90) {     /* clock or time zone changed, or first call */
        if (!s_next || now < s_last || now - s_next > LATE_S) plan();
    }
    s_last = now;
    if (s_snooze && now >= s_snooze) {
        ring();
    } else if (s_next && now >= s_next) {
        s_rung = s_next;
        if (!s_a[s_which].rep) { s_a[s_which].on = 0; s_a[s_which].rang = 1; save(); }
        s_unanswered = 0;
        ring();
        plan();
    }
    int64_t at = s_snooze && (!s_next || s_snooze < s_next) ? s_snooze : s_next;
    if (s_ring || !at || at - now > 60) return s_ring ? 250 : 60000;
    int64_t left = (at - now) * 1000 - ms + 5;
    return left < 5 ? 5 : (uint32_t)left;
}

bool alarm_phone_line(const char *line, size_t len)
{
    alarm_t t[PHONE_MAX];
    int n = alarm_parse(line, len, t, PHONE_MAX);
    if (n < 0) return false;
    portENTER_CRITICAL(&s_mux);
    memcpy(s_in, t, sizeof t);
    s_in_n = n;
    portEXIT_CRITICAL(&s_mux);
    return true;
}
