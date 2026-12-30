/*
 * face_scene.h — three faces painted pixel by pixel from where things really are:
 * the sky at this moment, the planets around the sun today, and glowing number tubes.
 * Painted in PSRAM, only when the picture changes; no animation.
 */
#pragma once
#include <stdbool.h>
#include <time.h>
#include "lvgl.h"

typedef enum { SCENE_SKY, SCENE_PLANETS, SCENE_NIXIE, SCENE_N } scene_t;

lv_obj_t *face_scene_create(lv_obj_t *parent, scene_t kind);    /* 240x240 container */
void      face_scene_set_time(const struct tm *tm, time_t utc, bool force);
void      face_scene_set_status(int batt_pct, bool charging, bool linked, int notifs);
void      face_scene_set_steps(long steps);                     /* < 0: counter off */
