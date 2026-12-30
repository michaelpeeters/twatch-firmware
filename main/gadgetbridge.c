/*
 * gadgetbridge.c — see gadgetbridge.h.
 *
 * Everything runs in the NimBLE host task; the app task only fills s_acts and
 * s_mcmd (under s_amux) and wakes the host with an event, as in ancs.c.
 * No periodic timer: with nothing to say, the link stays idle.
 */
#include "gadgetbridge.h"
#include "settings.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "ancs.h"
#include "ble.h"
#include "media.h"
#include "motion.h"
#include "power.h"
#include "wclock.h"
#include "app_events.h"
#include "gb_parse.h"
#include "gb_notif.h"
#include "emoji.h"
#include "gb_steps.h"
#include "alarm.h"
#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nimble/nimble_port.h"

static const char *TAG = "gb";

QueueHandle_t g_notif_queue;

/* 6e40000X-b5a3-f393-e0a9-e50e24dcca9e, little endian */
#define NUS_UUID(x) BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, \
                                     0x93, 0xf3, 0xa3, 0xb5, (x), 0x00, 0x40, 0x6e)
const ble_uuid128_t gb_uuid_svc = NUS_UUID(0x01);
static const ble_uuid128_t UUID_RX = NUS_UUID(0x02);
static const ble_uuid128_t UUID_TX = NUS_UUID(0x03);

#define LINE_MAX_LEN   4096        /* 400 characters of body, up to 6 bytes each, plus the rest */
#define HELLO_DELAY_MS 1500        /* after the MTU exchange, which Gadgetbridge does right after subscribing */
#define ACT_Q          4
#define MCMD_Q         4

static uint16_t s_conn = BLE_HS_CONN_HANDLE_NONE;
static uint16_t s_tx_handle;
static bool s_sub, s_enc, s_ready, s_host_inited;
static struct ble_npl_callout s_co_hello;
static struct ble_npl_event s_ev_action;

EXT_RAM_BSS_ATTR static char s_line[LINE_MAX_LEN];
static size_t s_len;
static bool s_skip;                /* line too long: ignored up to its end */
EXT_RAM_BSS_ATTR static gb_msg_t s_msg;
EXT_RAM_BSS_ATTR static ancs_notif_t s_notif;

static portMUX_TYPE s_amux = portMUX_INITIALIZER_UNLOCKED;
static struct { uint32_t uid; uint8_t action; } s_acts[ACT_Q];
static int s_acts_n;
static uint8_t s_mcmd[MCMD_Q];
static int s_mcmd_n;

static portMUX_TYPE s_mmux = portMUX_INITIALIZER_UNLOCKED;
EXT_RAM_BSS_ATTR static media_info_t s_media;
static volatile bool s_media_ev_posted;

/* ------------------------------------------------------------------ */
/* Watch → phone                                                        */
/* ------------------------------------------------------------------ */
/* One line, cut into notifications. Gadgetbridge drops the character before
 * '\n', hence "\r\n". */
static bool send_line(const char *json)
{
    if (!s_ready) return false;
    char b[192];
    int n = snprintf(b, sizeof(b), "%s\r\n", json);
    if (n >= (int)sizeof(b)) return false;
    int max = ble_att_mtu(s_conn) - 3;
    if (max < 20) max = 20;
    for (int o = 0; o < n; o += max) {
        int k = n - o < max ? n - o : max;
        struct os_mbuf *om = ble_hs_mbuf_from_flat(b + o, k);
        int rc = om ? ble_gatts_notify_custom(s_conn, s_tx_handle, om) : BLE_HS_ENOMEM;
        if (rc) { ESP_LOGW(TAG, "send rc=%d: %s", rc, json); return false; }
    }
    ESP_LOGI(TAG, "> %s", json);
    return true;
}

static void send_status(void)
{
    char j[64];
    snprintf(j, sizeof(j), "{\"t\":\"status\",\"bat\":%d,\"chg\":%d}", (int)ble_get_battery(), power_vbus() ? 1 : 0);
    send_line(j);
}

/* Gadgetbridge writes in 20-byte pieces until it has received a longer one:
 * the version line is padded to the MTU so that long notifications take fewer
 * radio events. */
static void co_hello_cb(struct ble_npl_event *ev)
{
    if (!s_ready) return;
    char j[160];
    int n = snprintf(j, sizeof(j), "{\"t\":\"ver\",\"fw\":\"%.20s\",\"hw\":\"T-Watch 2020\"", esp_app_get_description()->version);
    int want = ble_att_mtu(s_conn) - 3 - 2;              /* "\r\n" */
    while (n < want - 1 && n < (int)sizeof(j) - 2) j[n++] = ' ';
    j[n++] = '}';
    j[n] = 0;
    send_line(j);
    send_status();
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);     /* steps left over */
}

void gb_battery_changed(void) { send_status(); }

/* ---- steps ---- Gadgetbridge adds up the "act" samples of a day, so each one
 * carries the steps since the previous one. App task: gb_steps_tick(). */
#define STEPS_PERIOD_US (10 * 60 * 1000000LL)
#define STEP_Q          (MOTION_HIST_DAYS + 1)
static struct { time_t at; uint32_t n; } s_steps_q[STEP_Q];
static int s_steps_n;
static volatile bool s_steps_now;       /* the phone asked for a sync */

static void step_push(time_t at, uint32_t n)
{
    if (!n) return;
    portENTER_CRITICAL(&s_amux);
    if (s_steps_n < STEP_Q) { s_steps_q[s_steps_n].at = at; s_steps_q[s_steps_n++].n = n; }
    portEXIT_CRITICAL(&s_amux);
}

void gb_steps_tick(void)
{
    static gb_steps_t st = GB_STEPS_INIT;
    static int64_t last;
    if (!motion_steps_on() || !wclock_time_valid()) { st = (gb_steps_t)GB_STEPS_INIT; return; }
    int64_t now_us = esp_timer_get_time();
    if (st.day >= 0) {
        if (!s_ready || (!s_steps_now && last && now_us - last < STEPS_PERIOD_US)) return;
        portENTER_CRITICAL(&s_amux);
        bool busy = s_steps_n > 0;
        portEXIT_CRITICAL(&s_amux);
        if (busy) return;
        last = now_us;
        s_steps_now = false;
    }
    uint32_t hist[MOTION_HIST_DAYS], out[MOTION_HIST_DAYS + 1];
    time_t now = time(NULL), local = now + wclock_tz_offset_min() * 60;
    uint32_t today = motion_steps_today();
    motion_history(hist);
    int n = gb_steps_delta(&st, (int32_t)(local / 86400), today, hist, MOTION_HIST_DAYS, out);
    time_t midnight = now - local % 86400;
    for (int d = n - 1; d >= 0; d--) step_push(d ? midnight - (d - 1) * 86400 - 60 : now, out[d]);
    if (n) ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
}

/* ---- place ---- Asked by hand, for one fix: Gadgetbridge then sends a "gps" line every second until told to stop. */
#define PLACE_WAIT_US (60 * 1000000LL)
enum { GPS_IDLE, GPS_START, GPS_WAIT, GPS_STOP };
static volatile uint8_t s_gps;
static esp_timer_handle_t s_gps_timer;

static void gps_timeout_cb(void *arg)
{
    if (s_gps == GPS_IDLE || s_gps == GPS_STOP) return;
    s_gps = GPS_STOP;
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
    app_post_simple(EV_PLACE, INT32_MIN);
}

bool gb_place_ask(void)
{
    if (!s_ready) return false;
    if (s_gps == GPS_START || s_gps == GPS_WAIT) return true;
    const esp_timer_create_args_t a = { .callback = gps_timeout_cb, .name = "place" };
    if (!s_gps_timer && esp_timer_create(&a, &s_gps_timer) != ESP_OK) return false;
    s_gps = GPS_START;
    esp_timer_stop(s_gps_timer);
    esp_timer_start_once(s_gps_timer, PLACE_WAIT_US);
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
    return true;
}

static void on_gps(void)
{
    place_t p;
    if (s_gps == GPS_WAIT) {
        if (!place_parse(gb_get(&s_msg, "lat"), gb_get(&s_msg, "lon"), &p)) return;
        app_post_simple(EV_PLACE, (int32_t)((uint32_t)(uint16_t)p.lat10 << 16 | (uint16_t)p.lon10));
    } else if (s_gps != GPS_IDLE) return;      /* being stopped; when idle (watch restarted meanwhile): stop it again */
    s_gps = GPS_STOP;
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
}

static void ev_action_cb(struct ble_npl_event *ev)
{
    if (s_gps == GPS_START) s_gps = send_line("{\"t\":\"gps_power\",\"status\":true}") ? GPS_WAIT : GPS_START;
    if (s_gps == GPS_STOP) { send_line("{\"t\":\"gps_power\",\"status\":false}"); s_gps = GPS_IDLE; }
    static const char *const CMD[] = {
        [MEDIA_CMD_PLAY] = "play", [MEDIA_CMD_PAUSE] = "pause", [MEDIA_CMD_TOGGLE] = "playpause",
        [MEDIA_CMD_NEXT] = "next", [MEDIA_CMD_PREV] = "previous",
        [MEDIA_CMD_VOL_UP] = "volumeup", [MEDIA_CMD_VOL_DOWN] = "volumedown",
    };
    char j[80];
    for (;;) {
        uint32_t uid = 0;
        uint8_t act = 0, cmd = 0;
        bool a = false, m = false;
        time_t at = 0;
        uint32_t steps = 0;
        portENTER_CRITICAL(&s_amux);
        if (s_acts_n) {
            uid = s_acts[0].uid; act = s_acts[0].action; a = true;
            memmove(s_acts, s_acts + 1, --s_acts_n * sizeof(s_acts[0]));
        } else if (s_steps_n && s_ready && !s_mcmd_n) {
            at = s_steps_q[0].at; steps = s_steps_q[0].n;
            memmove(s_steps_q, s_steps_q + 1, --s_steps_n * sizeof(s_steps_q[0]));
        } else if (s_mcmd_n) {
            cmd = s_mcmd[0]; m = true;
            memmove(s_mcmd, s_mcmd + 1, --s_mcmd_n);
        }
        portEXIT_CRITICAL(&s_amux);
        if (!a && !m && !at) return;
        if (at) {
            snprintf(j, sizeof(j), "{\"t\":\"act\",\"ts\":%lld000,\"stp\":%lu}", (long long)at, (unsigned long)steps);
            send_line(j);
            continue;
        }
        if (m) {
            if (cmd >= sizeof(CMD) / sizeof(CMD[0])) continue;
            snprintf(j, sizeof(j), "{\"t\":\"music\",\"n\":\"%s\"}", CMD[cmd]);
        } else if (uid == GB_CALL_UID) {
            snprintf(j, sizeof(j), "{\"t\":\"call\",\"n\":\"%s\"}", act == 0 ? "accept" : "reject");
        } else if (uid == GB_FIND_UID) {
            continue;
        } else {
            snprintf(j, sizeof(j), "{\"t\":\"notify\",\"n\":\"dismiss\",\"id\":%ld}", (long)(int32_t)uid);
        }
        send_line(j);
    }
}

/* ------------------------------------------------------------------ */
/* Phone → watch                                                        */
/* ------------------------------------------------------------------ */
static void media_notify_app(void)
{
    if (!s_media_ev_posted) {
        s_media_ev_posted = true;
        app_post_simple(EV_MEDIA, 0);
    }
}

/* Gadgetbridge only sends the title and state when they change, never again
 * after a reconnection: keep the last known ones. */
static void media_set_available(bool available)
{
    portENTER_CRITICAL(&s_mmux);
    s_media.available = available;
    s_media.seq++;
    portEXIT_CRITICAL(&s_mmux);
    media_notify_app();
}

static void on_music(const char *t)
{
    static media_info_t m;               /* host task only: off the stack */
    portENTER_CRITICAL(&s_mmux);
    m = s_media;
    portEXIT_CRITICAL(&s_mmux);
    if (strcmp(t, "musicinfo") == 0) {
        long dur = gb_get_int(&s_msg, "dur", 0);
        emoji_from_text(m.title, sizeof(m.title), gb_get_str(&s_msg, "track", ""));
        emoji_from_text(m.artist, sizeof(m.artist), gb_get_str(&s_msg, "artist", ""));
        emoji_from_text(m.album, sizeof(m.album), gb_get_str(&s_msg, "album", ""));
        m.duration_s = dur > 0 ? (float)dur : 0;
    } else if (strcmp(t, "musicstate") == 0) {
        long pos = gb_get_int(&s_msg, "position", 0);
        m.state = strcmp(gb_get_str(&s_msg, "state", ""), "play") == 0 ? MEDIA_PLAYING : MEDIA_PAUSED;
        m.rate = 1.0f;
        m.elapsed_s = pos > 0 ? (float)pos : 0;
        m.elapsed_at_us = esp_timer_get_time();
    } else {                             /* audio: volume 0..100 */
        long v = gb_get_int(&s_msg, "v", -1);
        m.volume = v < 0 ? -1.0f : v > 100 ? 1.0f : (float)v / 100.0f;
    }
    m.seq++;
    portENTER_CRITICAL(&s_mmux);
    s_media = m;
    portEXIT_CRITICAL(&s_mmux);
    ESP_LOGI(TAG, "< %s: « %s » %s", t, m.title, m.state == MEDIA_PLAYING ? "playing" : "paused");
    media_notify_app();
}

static void handle_line(void)
{
    if (alarm_phone_line(s_line, s_len)) { app_post_simple(EV_MEDIA, 0); return; }   /* the event just wakes the app task */
    switch (gb_parse_line(s_line, s_len, &s_msg)) {
    case GB_LINE_SETTIME: {
        if (s_msg.time < 1700000000) return;
        int32_t off = s_msg.tz_min != INT32_MIN ? s_msg.tz_min : wclock_tz_offset_min();
        /* EV_TIME_SYNC carries the local time (as sent by iOS) */
        app_event_t ev = { .type = EV_TIME_SYNC, .a = off, .t = s_msg.time + (int64_t)off * 60 };
        app_post(&ev);
        ble_diag("time %+ld min", (long)off);
        return;
    }
    case GB_LINE_MSG: {
        const char *t = gb_get_str(&s_msg, "t", "");
        if (strcmp(t, "actfetch") == 0) {    /* sync button */
            s_steps_now = true;
            app_post_simple(EV_MEDIA, 0);    /* just wakes the app task */
            return;
        }
        if (strcmp(t, "gps") == 0) { on_gps(); return; }
        if (strncmp(t, "music", 5) == 0 || strcmp(t, "audio") == 0) { on_music(t); return; }
        switch (gb_to_notif(&s_msg, &s_notif)) {
        case GB_ACT_ADD: {
            struct tm tm;
            wclock_local_tm(&tm);        /* Gadgetbridge gives no date: arrival time */
            strftime(s_notif.date, sizeof(s_notif.date), "%Y%m%dT%H%M%S", &tm);
            if (xQueueSend(g_notif_queue, &s_notif, 0) != pdTRUE) ESP_LOGW(TAG, "notification queue full");
            app_post_simple(EV_NOTIF, 0);
            return;
        }
        case GB_ACT_REMOVE:
            app_post_simple(EV_NOTIF_REMOVED, (int32_t)s_notif.uid);
            return;
        default:
            ESP_LOGD(TAG, "ignored: %s", t);
            return;
        }
    }
    default:
        return;
    }
}

static void feed(const uint8_t *d, int n)
{
    for (int i = 0; i < n; i++) {
        if (d[i] == '\n') {
            if (!s_skip && s_len) { s_line[s_len] = 0; handle_line(); }
            else if (s_skip) ESP_LOGW(TAG, "line too long, ignored");
            s_len = 0;
            s_skip = false;
        } else if (s_len < sizeof(s_line) - 1) {
            s_line[s_len++] = (char)d[i];
        } else {
            s_skip = true;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Nordic UART service                                                  */
/* ------------------------------------------------------------------ */
static int rx_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return BLE_ATT_ERR_UNLIKELY;
    for (const struct os_mbuf *om = ctxt->om; om; om = SLIST_NEXT(om, om_next)) feed(om->om_data, om->om_len);
    return 0;
}

static int tx_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg) { return 0; }

/* Writing needs a link paired with the code: a stranger nearby can neither
 * send notifications to the watch nor receive its replies (s_ready). */
const struct ble_gatt_chr_def gb_chrs[] = {
    {
        .uuid = &UUID_RX.u,
        .access_cb = rx_access,
        .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP |
                 BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_WRITE_AUTHEN,
    },
    {
        .uuid = &UUID_TX.u,
        .access_cb = tx_access,
        .val_handle = &s_tx_handle,
        .flags = BLE_GATT_CHR_F_NOTIFY,
    },
    { 0 },
};

static void check_ready(void)
{
    if (s_ready || !s_sub || !s_enc) return;
    s_ready = true;
    media_set_available(true);
    ble_internal_ancs_ready(s_conn);
    ble_diag("Gadgetbridge OK");
    ble_npl_callout_reset(&s_co_hello, ble_npl_time_ms_to_ticks32(HELLO_DELAY_MS));
}

void gb_on_subscribe(uint16_t conn, uint16_t attr, bool notify)
{
    if (conn != s_conn || attr != s_tx_handle) return;
    s_sub = notify;
    if (notify) check_ready();
    else s_ready = false;
}

/* ------------------------------------------------------------------ */
/* media.h                                                              */
/* ------------------------------------------------------------------ */
void media_get(media_info_t *out)
{
    s_media_ev_posted = false;
    portENTER_CRITICAL(&s_mmux);
    *out = s_media;
    portEXIT_CRITICAL(&s_mmux);
}

float media_position_s(const media_info_t *m)
{
    float p = m->elapsed_s;
    if (m->state == MEDIA_PLAYING && m->elapsed_at_us) p += (float)(esp_timer_get_time() - m->elapsed_at_us) / 1e6f;
    if (m->duration_s > 0 && p > m->duration_s) p = m->duration_s;
    return p < 0 ? 0 : p;
}

void media_command(uint8_t cmd)
{
    if (!ble_running() || !s_host_inited) return;
    portENTER_CRITICAL(&s_amux);
    if (s_mcmd_n < MCMD_Q) s_mcmd[s_mcmd_n++] = cmd;
    portEXIT_CRITICAL(&s_amux);
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
}

/* ------------------------------------------------------------------ */
/* ancs.h                                                               */
/* ------------------------------------------------------------------ */
bool ancs_idle(void) { return s_ready; }
bool ancs_ready(void) { return s_ready; }

void ancs_module_init(void)
{
    g_notif_queue = xQueueCreate(6, sizeof(ancs_notif_t));
    assert(g_notif_queue);
    s_media.volume = -1;
}

void ancs_host_init(void)
{
    ble_npl_callout_init(&s_co_hello, nimble_port_get_dflt_eventq(), co_hello_cb, NULL);
    ble_npl_event_init(&s_ev_action, ev_action_cb, NULL);
    s_host_inited = true;
}

void ancs_host_deinit(void)
{
    s_host_inited = false;
    ble_npl_callout_deinit(&s_co_hello);
    ancs_on_disconnect();
}

void ancs_on_connect(uint16_t conn)
{
    s_conn = conn;
    s_sub = s_enc = s_ready = false;
    s_len = 0;
    s_skip = false;
}

void ancs_on_encrypted(uint16_t conn)
{
    if (conn != s_conn) return;
    s_enc = true;
    if (s_ready) ble_internal_set_state(BLE_ST_READY);      /* key refresh: ble.c went back to SECURED */
    else check_ready();
}

void ancs_on_disconnect(void)
{
    if (s_host_inited) ble_npl_callout_stop(&s_co_hello);
    s_conn = BLE_HS_CONN_HANDLE_NONE;
    s_sub = s_enc = s_ready = false;
    portENTER_CRITICAL(&s_amux);
    s_acts_n = s_mcmd_n = 0;             /* steps stay queued for the next connection */
    portEXIT_CRITICAL(&s_amux);
    media_set_available(false);
}

void ancs_on_notify_rx(uint16_t conn, uint16_t attr, struct os_mbuf *om) { }   /* client side: unused */

void ancs_request_action(uint32_t uid, uint8_t action)
{
    if (!ble_running() || !s_host_inited) return;
    portENTER_CRITICAL(&s_amux);
    if (s_acts_n < ACT_Q) {
        s_acts[s_acts_n].uid = uid;
        s_acts[s_acts_n++].action = action;
    }
    portEXIT_CRITICAL(&s_amux);
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &s_ev_action);
}
