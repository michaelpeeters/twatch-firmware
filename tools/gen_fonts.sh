#!/usr/bin/env bash
# Régénère les polices de main/fonts/ (lv_font_conv, npm i -g lv_font_conv).
# LVGL_DIR = clone de lvgl v9.2.2 (contient scripts/built_in_font/).
set -euo pipefail
LVGL_DIR=${LVGL_DIR:?chemin vers lvgl}
cd "$(dirname "$0")/../main/fonts"
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 44 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x20,0x25,0x2B-0x3A --format lvgl --lv-include lvgl.h --lv-font-name font_num_44 -o font_num_44.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 11 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x20-0x7E,0xA0-0xFF,0x152-0x153,0x2019,0x2026 --format lvgl --lv-include lvgl.h --lv-font-name font_small_11 -o font_small_11.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 16 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x20-0x7E,0xA0-0xFF,0x152-0x153,0x178,0x2013-0x2014,0x2018-0x2019,0x201C-0x201E,0x2022,0x2026,0x20AC --font "$LVGL_DIR"/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff -r 0xF001,0xF00B,0xF00C,0xF00D,0xF011,0xF013,0xF015,0xF021,0xF053,0xF054,0xF077,0xF078,0xF0E7,0xF0F3,0xF1F6,0xF240,0xF241,0xF242,0xF243,0xF244,0xF293,0xF2ED,0xF0E0,0xF095,0xF086,0xF048,0xF04B,0xF04C,0xF051,0xF027,0xF028,0xF06E,0xF2F2,0xF252,0xF0EB,0xF186,0xF1DE,0xF00A,0xF04D,0xF26C,0xF519,0xF1EB,0xF023,0xF1FE,0xF025,0xF2CE,0xF554,0xF6E2,0xF026 --format lvgl --lv-include lvgl.h --lv-font-name font_text_16 -o font_text_16.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 72 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x30-0x3A --format lvgl --lv-include lvgl.h --lv-font-name font_time_72 -o font_time_72.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 20 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x20-0x7E,0xA0-0xFF,0x152-0x153,0x178,0x2013-0x2014,0x2018-0x2019,0x201C-0x201E,0x2022,0x2026,0x20AC --font "$LVGL_DIR"/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff -r 0xF001,0xF00B,0xF00C,0xF00D,0xF011,0xF013,0xF015,0xF021,0xF053,0xF054,0xF077,0xF078,0xF0E7,0xF0F3,0xF1F6,0xF240,0xF241,0xF242,0xF243,0xF244,0xF293,0xF2ED,0xF0E0,0xF095,0xF086,0xF048,0xF04B,0xF04C,0xF051,0xF027,0xF028,0xF06E,0xF2F2,0xF252,0xF0EB,0xF186,0xF1DE,0xF00A,0xF04D,0xF26C,0xF519,0xF1EB,0xF023,0xF1FE,0xF025,0xF2CE,0xF554,0xF6E2,0xF026 --format lvgl --lv-include lvgl.h --lv-font-name font_title_20 -o font_title_20.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 14 --font "$LVGL_DIR"/scripts/built_in_font/Montserrat-Medium.ttf -r 0x20-0x7E,0xA0-0xFF,0x152-0x153,0x2019,0x201C-0x201E,0x2026 --format lvgl --lv-include lvgl.h --lv-font-name font_small_14 -o font_small_14.c
# smileys: font_emoji (emoji_font.c) draws what these fonts do not have
sed -i 's/\.fallback = NULL,/.fallback = \&font_emoji,/; s/^#ifndef FONT_T.*\|^#ifndef FONT_SMALL.*/LV_FONT_DECLARE(font_emoji)\n\n&/' font_text_16.c font_title_20.c font_small_14.c
# Console face, condensed capitals. ANTONIO = Antonio[wght].ttf (Google Fonts) cut at 600: fonttools varLib.instancer Antonio.ttf wght=600
ANTONIO=${ANTONIO:?path to Antonio SemiBold ttf}
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 84 --font "$ANTONIO" -r 0x30-0x3A --format lvgl --lv-include lvgl.h --lv-font-name font_cond_84 -o font_cond_84.c
lv_font_conv --no-compress --no-prefilter --bpp 4 --size 24 --font "$ANTONIO" -r 0x20-0x7E,0xC0-0xDE --font "$LVGL_DIR"/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff -r 0xF0E7,0xF0F3,0xF293,0xF554 --format lvgl --lv-include lvgl.h --lv-font-name font_cond_24 -o font_cond_24.c
# Retro faces: RETRO = folder with DSEG7Classic-Bold.ttf, DSEG14Classic-Bold.ttf (github.com/keshikan/DSEG),
# PressStart2P-Regular.ttf, VT323-Regular.ttf and BebasNeue-Regular.ttf (Google Fonts)
if [ -n "${RETRO:-}" ]; then
    conv() { n=$1; shift; lv_font_conv --no-compress --no-prefilter --format lvgl --lv-include lvgl.h "$@" --lv-font-name "$n" -o "$n.c"; }
    conv font_seg_54 --bpp 4 --size 54 --font "$RETRO/DSEG7Classic-Bold.ttf" -r 0x30-0x3A
    conv font_seg_26 --bpp 4 --size 26 --font "$RETRO/DSEG7Classic-Bold.ttf" -r 0x30-0x39 --font "$RETRO/DSEG14Classic-Bold.ttf" -r 0x41-0x5A,0x7E
    conv font_pixel_16 --bpp 1 --size 16 --font "$RETRO/PressStart2P-Regular.ttf" -r 0x20-0x7E,0xC0-0xDE
    conv font_pixel_40 --bpp 1 --size 40 --font "$RETRO/PressStart2P-Regular.ttf" -r 0x30-0x3A,0xD8
    conv font_ttx_24 --bpp 4 --size 24 --font "$RETRO/VT323-Regular.ttf" -r 0x20-0x7E,0xA0-0xFF
    conv font_ttx_110 --bpp 2 --size 110 --font "$RETRO/VT323-Regular.ttf" -r 0x30-0x3A
    conv font_flip_116 --bpp 4 --size 116 --font "$RETRO/BebasNeue-Regular.ttf" -r 0x30-0x39
fi
