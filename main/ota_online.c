/* ota_online.c — see ota_online.h */
#include "ota_online.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "app_events.h"
#include "gh_release.h"
#include "i18n.h"
#include "ota.h"
#include "power.h"
#include "wifi_sta.h"

static const char *TAG = "otanet";

#define BUF_LEN   4096
#if CONFIG_TW_PHONE_ANDROID
#define IPHONE    false
#else
#define IPHONE    true                       /* its own file: the Android one would end the trial */
#endif
#define WAIT_MS   (3 * 60 * 1000)            /* time to say yes */

static bool s_busy;                          /* app task: from check to close */
static volatile bool s_quit, s_go, s_done;
static char s_ver[32], s_location[200];
static const char *volatile s_msg = "";      /* N_() */
static char s_detail[48];

static void post_ev(int32_t code) { app_post_simple(EV_OTA, code); }

static void on_status(bool failed, const char *msg, const char *detail)
{
    s_msg = msg;
    strlcpy(s_detail, detail, sizeof s_detail);
    if (!failed) post_ev(OTA_EV_NET_STEP);   /* a failure is posted once, at the end */
}

static esp_err_t http_ev(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_HEADER && e->header_key && e->header_value && !strcasecmp(e->header_key, "Location"))
        strlcpy(s_location, e->header_value, sizeof s_location);
    return ESP_OK;
}

static esp_http_client_handle_t client(const char *url)
{
    esp_http_client_config_t cfg = {
        .url = url,
        .event_handler = http_ev,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 10000,
        .buffer_size = 2048,
        .buffer_size_tx = 2048,              /* GitHub sends us on to an address of about 1000 characters */
        .user_agent = "twatch-firmware",
    };
    return esp_http_client_init(&cfg);
}

/* The page of the latest release sends us on to .../tag/t-watch-<version> */
static bool ask_version(void)
{
    on_status(false, N_("Recherche de la dernière version…"), "");
    esp_http_client_handle_t c = client(GH_PROJECT "/releases/latest");
    if (!c) { on_status(true, N_("Mémoire insuffisante"), ""); return false; }
    esp_http_client_set_method(c, HTTP_METHOD_HEAD);
    s_location[0] = 0;
    esp_err_t e = esp_http_client_open(c, 0);
    if (e == ESP_OK) esp_http_client_fetch_headers(c);
    int status = e == ESP_OK ? esp_http_client_get_status_code(c) : -1;
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    ESP_LOGI(TAG, "latest: %d %s", status, s_location);
    if (gh_version_from_url(s_location, s_ver, sizeof s_ver)) return true;
    char d[24] = "";
    if (status > 0) snprintf(d, sizeof d, "HTTP %d", status);
    on_status(true, N_("GitHub injoignable"), d);
    return false;
}

/* The file goes to the slot that is not in use; the running one is not touched */
static bool download(void)
{
    char url[200], ver[32];
    const esp_partition_t *dst = esp_ota_get_next_update_partition(NULL);
    esp_ota_handle_t h = 0;
    bool ok = false;
    int status = 0;
    const char *why = N_("Transfert interrompu : réessayer");
    char *buf = heap_caps_malloc(BUF_LEN, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    esp_http_client_handle_t c = buf && dst && gh_update_url(s_ver, IPHONE, url, sizeof url) ? client(url) : NULL;
    if (!c) { free(buf); on_status(true, N_("Mémoire insuffisante"), ""); return false; }
    for (int i = 0; i < 5; i++) {
        if (esp_http_client_open(c, 0) != ESP_OK) { status = -1; break; }
        esp_http_client_fetch_headers(c);
        status = esp_http_client_get_status_code(c);
        if (status < 300 || status >= 400 || esp_http_client_set_redirection(c) != ESP_OK) break;
        esp_http_client_close(c);
    }
    int64_t len = esp_http_client_get_content_length(c), done = 0;
    int last = -1;
    if (status != 200) { why = N_("GitHub injoignable"); goto out; }
    if (len <= 0 || len > dst->size) { why = N_("Fichier trop gros"); goto out; }
    ESP_LOGI(TAG, "%s: %d bytes to %s", s_ver, (int)len, dst->label);
    while (done < len && !s_quit) {
        int n = esp_http_client_read(c, buf, BUF_LEN);
        if (n <= 0) goto out;
        if (!h) {
            /* what arrives must be this firmware, in the version we asked for */
            if (ota_image_head(buf, n, ver, sizeof ver) || strcmp(ver, s_ver)) { why = N_("Fichier refusé (pas un firmware T-Watch ?)"); goto out; }
            if (esp_ota_begin(dst, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK) { why = N_("Erreur d'écriture"); goto out; }
        }
        if (esp_ota_write(h, buf, n) != ESP_OK) { why = N_("Erreur d'écriture"); goto out; }
        done += n;
        int pct = (int)(done * 100 / len);
        if (pct != last) { last = pct; post_ev(pct); }
    }
    if (s_quit || done != len) goto out;
    {
        esp_err_t e = esp_ota_end(h);        /* checks the whole image (SHA-256) */
        h = 0;
        if (e != ESP_OK) { why = N_("Fichier refusé (pas un firmware T-Watch ?)"); goto out; }
        if (esp_ota_set_boot_partition(dst) != ESP_OK) { why = N_("Erreur d'écriture"); goto out; }
    }
    ESP_LOGI(TAG, "%s installed on %s", s_ver, dst->label);
    ok = true;
out:
    if (h) esp_ota_abort(h);
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    free(buf);
    if (!ok) {
        char d[24] = "";
        if (status > 0 && status != 200) snprintf(d, sizeof d, "HTTP %d", status);
        ESP_LOGW(TAG, "failed at %d of %d, status %d: %s", (int)done, (int)len, status, why);
        on_status(true, why, d);
    }
    return ok;
}

static int32_t run(void)
{
    wrx_cfg_t *cfg = heap_caps_malloc(sizeof *cfg, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!cfg) { on_status(true, N_("Mémoire insuffisante"), ""); return OTA_EV_NET_FAIL; }
    wrx_cfg_load(cfg);
    bool up = wsta_start(WIFI_PS_NONE) && wsta_connect(cfg, &s_quit, on_status);
    memset(cfg, 0, sizeof *cfg);
    free(cfg);
    if (s_quit) return OTA_EV_NET_END;
    if (!up || !ask_version()) return s_quit ? OTA_EV_NET_END : OTA_EV_NET_FAIL;
    if (gh_version_cmp(s_ver, esp_app_get_description()->version) <= 0) return OTA_EV_NET_LATEST;
    post_ev(OTA_EV_NET_FOUND);
    for (int t = 0; t < WAIT_MS && !s_go && !s_quit; t += 100) vTaskDelay(pdMS_TO_TICKS(100));
    if (s_quit || !s_go) return OTA_EV_NET_END;
    if (download()) return OTA_EV_NET_DONE;
    return s_quit ? OTA_EV_NET_END : OTA_EV_NET_FAIL;
}

static void task(void *arg)
{
    int32_t end = run();
    wsta_stop();
    s_done = true;
    post_ev(end);
    vTaskDelete(NULL);
}

bool ota_online_known(void)
{
    wrx_cfg_t *c = heap_caps_malloc(sizeof *c, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!c) return false;
    wrx_cfg_load(c);
    bool any = false;
    for (int i = 0; i < WRX_NETS; i++) any |= c->ssid[i][0] != 0;
    memset(c, 0, sizeof *c);
    free(c);
    return any;
}

const char *ota_online_check(void)
{
    if (s_busy) return NULL;
    if (!power_vbus() && power_percent() < OTA_MIN_BATT_PCT) return N_("Batterie trop faible (30 % mini) : brancher l'USB");
    if (!ota_online_known()) return N_("Wi-Fi inconnu. Toucher « Par le téléphone » et le saisir sur la page.");
    s_quit = s_go = s_done = false;
    s_ver[0] = s_detail[0] = 0;
    s_msg = "";
    if (wsta_init("OTA") != ESP_OK) return N_("Erreur Wi-Fi (mémoire ?)");
    power_hold_active(true);
    /* internal stack: this task writes to flash */
    if (xTaskCreatePinnedToCore(task, "otanet", 8192, NULL, 5, NULL, 0) != pdPASS) {
        power_hold_active(false);
        wsta_deinit();
        return N_("Mémoire insuffisante");
    }
    s_busy = true;
    return NULL;
}

void ota_online_install(void) { s_go = true; }
void ota_online_cancel(void) { s_quit = true; }

void ota_online_close(void)
{
    if (!s_busy || !s_done) return;
    s_busy = false;
    wsta_deinit();
    power_hold_active(false);
}

bool ota_online_busy(void) { return s_busy; }
const char *ota_online_version(void) { return s_ver; }

void ota_online_text(char *b, size_t n)
{
    const char *m = s_msg;
    snprintf(b, n, "%s%s%s", *m ? _(m) : "", s_detail[0] ? " : " : "", s_detail);
}
