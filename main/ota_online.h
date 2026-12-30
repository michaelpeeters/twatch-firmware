/*
 * ota_online.h — update straight from GitHub, over a known Wi-Fi network.
 *
 * Only by hand: a task joins the network, reads which release is the latest,
 * waits for a yes, then writes the file to the other app slot. The same checks
 * as ota.c: right project, complete image, and back to the old version if the
 * new one does not run for 30 s. The connection to GitHub is verified (TLS).
 *
 * The app task calls these; results arrive as EV_OTA codes (ota.h).
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

bool        ota_online_known(void);          /* a Wi-Fi network is stored */
const char *ota_online_check(void);          /* NULL: started; otherwise the reason */
void        ota_online_install(void);        /* after OTA_EV_NET_FOUND */
void        ota_online_cancel(void);         /* ends with OTA_EV_NET_END */
void        ota_online_close(void);          /* after the last event: Wi-Fi off, Bluetooth back */
bool        ota_online_busy(void);
const char *ota_online_version(void);        /* latest version, "0.33.1-v3.9" */
void        ota_online_text(char *b, size_t n);   /* translated step or reason */
