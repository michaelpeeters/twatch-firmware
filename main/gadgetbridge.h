/*
 * gadgetbridge.h — Android link: the watch poses as a Bangle.js for the
 * Gadgetbridge app (Nordic UART service, one JSON-like line per message).
 *
 * gadgetbridge.c implements the same interface as ancs.c (ancs.h, media.h),
 * so the UI does not know which phone is connected. Only ble.c needs this file.
 */
#pragma once
#include "host/ble_hs.h"

#define GB_DEVICE_NAME "Bangle.js T-Watch"   /* Gadgetbridge matches "Bangle\\.js.*" */

extern const ble_uuid128_t gb_uuid_svc;
extern const struct ble_gatt_chr_def gb_chrs[];

void gb_on_subscribe(uint16_t conn, uint16_t attr, bool notify);
void gb_battery_changed(void);               /* host task */
bool gb_place_ask(void);                     /* app task: asks the phone once where it is, answer in EV_PLACE */
void gb_steps_tick(void);                    /* app task, every loop: cheap */
