/* emoji_font.c — font_emoji: the smileys of emoji_data.c as a font of small pictures (CONFIG_LV_USE_IMGFONT) */
#include "emoji.h"
#include "fonts/fonts.h"

static bool glyph_dsc(const lv_font_t *f, lv_font_glyph_dsc_t *d, uint32_t cp, uint32_t next)
{
    if (cp < EMOJI_CP || cp >= EMOJI_CP + (uint32_t)emoji_count) return false;
    d->adv_w = EMOJI_PX + 1;
    d->box_w = d->box_h = EMOJI_PX;
    d->ofs_x = 0;
    d->ofs_y = -4;
    d->format = LV_FONT_GLYPH_FORMAT_IMAGE;
    d->is_placeholder = 0;
    d->gid.index = cp - EMOJI_CP;
    return true;
}

/* one picture at a time: LVGL draws a letter before it asks for the next */
static const void *glyph_bitmap(lv_font_glyph_dsc_t *d, lv_draw_buf_t *unused)
{
    static uint32_t px[EMOJI_PX * EMOJI_PX];
    static const lv_image_dsc_t img = {
        .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_ARGB8888, .w = EMOJI_PX, .h = EMOJI_PX,
                    .stride = EMOJI_PX * 4 },
        .data_size = sizeof px, .data = (const uint8_t *)px,
    };
    uint32_t pal[16];
    const uint8_t *p = emoji_tab[d->gid.index].px;
    lv_memcpy(pal, p, sizeof pal);
    p += sizeof pal;
    for (int i = 0; i < EMOJI_PX * EMOJI_PX; i += 2, p++) {
        px[i] = pal[*p >> 4];
        px[i + 1] = pal[*p & 15];
    }
    return &img;
}

const lv_font_t font_emoji = {
    .get_glyph_dsc = glyph_dsc,
    .get_glyph_bitmap = glyph_bitmap,
    .line_height = EMOJI_PX + 1,
    .base_line = 4,
};
