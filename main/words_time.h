/* words_time.h — which letters say the time (no LVGL: tested on the PC). */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define WT_ROWS 10
#define WT_COLS 11

/* The grid of a language (i18n.h), WT_ROWS strings of WT_COLS letters */
const char *const *wt_grid(int lang);
/* lit[row] = one bit per column. Returns the number of words, 0 on error. */
int wt_light(int lang, int hour, int min, uint16_t lit[WT_ROWS]);
