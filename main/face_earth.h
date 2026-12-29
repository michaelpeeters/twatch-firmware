/*
 * face_earth.h — the Earth from space, lit by the real sun: day side, night
 * side with city lights, and the line between them where it is right now.
 */
#pragma once
#include <stdbool.h>
#include <time.h>
#include "lvgl.h"

lv_obj_t *face_earth_create(lv_obj_t *parent);             /* 240x240 container */
void      face_earth_set_time(const struct tm *local, time_t utc, bool force);
void      face_earth_set_status(int batt_pct, bool charging, bool linked, int notifs);

/* Sun direction (unit vector) in the view frame: x right, y up, z to the viewer */
void      face_earth_sun(time_t utc, float v[3]);
