/*
 * face_words.h — the time in words, in the language of the interface:
 * lit letters in a 10 x 11 grid, plus four dots for the minutes in between.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include "words_time.h"
#include "lvgl.h"

lv_obj_t *face_words_create(lv_obj_t *parent);             /* 240x240 container */
void      face_words_set_time(const struct tm *tm, bool force);
void      face_words_set_status(int batt_pct, bool charging, bool linked, int notifs);
