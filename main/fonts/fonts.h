#pragma once
#include "lvgl.h"
/* Polices générées par lv_font_conv depuis Montserrat-Medium (LVGL) :
 * Latin-1 + Œœ Ÿ, tirets/guillemets/apostrophes typographiques, … et €,
 * plus les icônes FontAwesome utilisées par LV_SYMBOL_*. */
LV_FONT_DECLARE(font_text_16)
LV_FONT_DECLARE(font_title_20)
LV_FONT_DECLARE(font_num_44)    /* chiffres, espace, % + , - . / : */
LV_FONT_DECLARE(font_time_72)   /* chiffres et ':' */
LV_FONT_DECLARE(font_small_14)  /* Latin-1, secondary text */
LV_FONT_DECLARE(font_small_11)  /* Latin-1, textes de cadran */
LV_FONT_DECLARE(font_lcars_84)  /* Antonio SemiBold: digits and ':' */
LV_FONT_DECLARE(font_seg_54)    /* seven segments: digits and ':' (face_retro.c, as the next six) */
LV_FONT_DECLARE(font_seg_26)    /* digits; capitals and '~' (all segments) in 14 segments */
LV_FONT_DECLARE(font_pixel_16)  /* 8x8 pixels: ASCII, accented capitals */
LV_FONT_DECLARE(font_pixel_40)  /* digits, ':' and U+00D8 as slashed zero */
LV_FONT_DECLARE(font_ttx_24)    /* terminal, Latin-1 */
LV_FONT_DECLARE(font_ttx_110)   /* digits and ':' */
LV_FONT_DECLARE(font_flip_116)  /* digits */
LV_FONT_DECLARE(font_lcars_24)  /* Antonio SemiBold: ASCII, accented capitals, 4 icons */
LV_FONT_DECLARE(font_emoji)     /* smileys, fallback of text_16, title_20 and small_14 (emoji_font.c) */
