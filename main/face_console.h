/*
 * face_console.h — control panel: coloured side blocks (battery,
 * notifications, phone link), large time, date, year and day number, steps.
 * Static drawing, redrawn only when something changes.
 */
#pragma once
#include <stdbool.h>
#include <time.h>
#include "lvgl.h"

lv_obj_t *face_console_create(lv_obj_t *parent);             /* 240x240 container */
void      face_console_set_time(const struct tm *tm, bool force);
void      face_console_set_status(int batt_pct, bool charging, bool linked, int notifs);
void      face_console_set_steps(long steps);                /* < 0: counter off */
