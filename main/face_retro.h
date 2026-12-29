/*
 * face_retro.h — six faces for people who grew up around 1980: digital watch,
 * teletext page, clock radio, arcade game, flip clock, home computer.
 * One drawing callback and a few labels each; redrawn only when something
 * changes. Two small animations, only while the screen is on: the invaders
 * march once a second, the computer's cursor blinks.
 */
#pragma once
#include <stdbool.h>
#include <time.h>
#include "lvgl.h"

typedef enum { RETRO_LCD, RETRO_TELETEXT, RETRO_RADIO, RETRO_ARCADE, RETRO_FLIP, RETRO_COMPUTER, RETRO_N } retro_t;

lv_obj_t *face_retro_create(lv_obj_t *parent, retro_t kind);    /* 240x240 container */
void      face_retro_set_time(const struct tm *tm, bool force);
void      face_retro_set_status(int batt_pct, bool charging, bool linked, int notifs);
void      face_retro_set_steps(long steps);                     /* < 0: counter off */
