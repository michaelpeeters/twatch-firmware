/*
 * emoji.h — smileys in messages. Gadgetbridge turns each one into text before sending: 😀 = ":-D",
 * 👍 = ":+1:". emoji_from_text() turns that back into one character per smiley, in a private range, and
 * font_emoji (fallback of the text fonts) draws it. Names and pictures: emoji_data.c, made by tools/gen_emoji.py.
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define EMOJI_CP  0xF0000u         /* character of entry 0; private range, 4 bytes in UTF-8 */
#define EMOJI_PX  20

typedef struct {
    const char *name;
    uint8_t     px[16 * 4 + EMOJI_PX * EMOJI_PX / 2];     /* 16 colours B G R A, then 4 bits per pixel */
} emoji_t;
extern const emoji_t emoji_tab[];  /* sorted by name */
extern const int     emoji_count;

/* copies src to dst (size bytes with the final 0), names and text smileys replaced; returns the length */
size_t emoji_from_text(char *dst, size_t size, const char *src);
