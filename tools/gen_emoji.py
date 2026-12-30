#!/usr/bin/env python3
"""Makes main/emoji_data.c: pictures and names of the smileys Gadgetbridge can send.

  tools/gen_emoji.py emoji.json NotoColorEmoji.ttf main/emoji_data.c

emoji.json is assets/emoticons/emoji.json from the Gadgetbridge apk (its emojify library):
Gadgetbridge sends the first alias of an emoji as ":alias:". Needs Pillow (with raqm) and numpy.
Picture: 20 x 20, 16 colours of its own (RGBA), 4 bits per pixel = 264 bytes.
"""
import json, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, features

N, K = 20, 16
src, ttf, out = sys.argv[1:4]
assert features.check('raqm'), 'Pillow without raqm cannot draw flags and combined emoji'
font = ImageFont.truetype(ttf, 109)

def picture(e):
    im = Image.new('RGBA', (400, 160), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if d.textlength(e, font=font) > 150: return None           # drawn as separate signs: not in the font
    d.text((10, 10), e, font=font, embedded_color=True)
    b = im.getbbox()
    if not b: return None
    im = im.crop(b)
    m = max(im.size)
    sq = Image.new('RGBA', (m, m), (0, 0, 0, 0))
    sq.paste(im, ((m - im.width) // 2, (m - im.height) // 2))
    a = np.asarray(sq, dtype=np.float32) / 255
    a = np.dstack([a[..., :3] * a[..., 3:], a[..., 3]])        # premultiplied: clean edges
    ch = [np.asarray(Image.fromarray(a[..., i]).resize((N, N), Image.LANCZOS)) for i in range(4)]
    return np.clip(np.dstack(ch), 0, 1).reshape(-1, 4)

def quantize(p):
    """k-means, started from evenly spread pixels; colour 0 is transparent"""
    u = np.unique(p[p[:, 3] > 0.02], axis=0)
    c = [np.zeros(4, np.float32)]
    while len(c) < K:                                          # farthest point
        dist = np.min(((u[:, None] - np.array(c)[None]) ** 2).sum(2), axis=1)
        if dist.max() < 1e-5: c.append(np.zeros(4, np.float32)); continue
        c.append(u[dist.argmax()])
    c = np.array(c)
    for _ in range(12):
        i = ((p[:, None] - c[None]) ** 2).sum(2).argmin(1)
        for k in range(1, K):
            if (i == k).any(): c[k] = p[i == k].mean(0)
    return c, ((p[:, None] - c[None]) ** 2).sum(2).argmin(1)

pics, names, skipped = [], [], []
for e in json.load(open(src)):
    if not e.get('aliases'): continue
    p = picture(e['emoji'])
    if p is None: skipped.append(e['aliases'][0]); continue
    c, i = quantize(p)
    a = c[:, 3:]
    rgb = np.where(a > 0, c[:, :3] / np.maximum(a, 1e-3), 0)
    pal = np.clip(np.hstack([rgb[:, ::-1], a]) * 255 + .5, 0, 255).astype(np.uint8)       # B G R A
    names.append((e['aliases'][0], len(pics)))
    pics.append(pal.tobytes() + (i[0::2] << 4 | i[1::2]).astype(np.uint8).tobytes())
names.sort(key=lambda n: n[0].encode())
with open(out, 'w') as f:
    f.write('/* Made by tools/gen_emoji.py: do not edit. Pictures: Noto Color Emoji (Google), SIL OFL 1.1. */\n#include "emoji.h"\n\n')
    f.write(f'const int emoji_count = {len(names)};\n\n/* sorted by name */\nconst emoji_t emoji_tab[] = {{\n')
    for n, i in names: f.write(f'    {{ "{n}", {{ {",".join(map(str, pics[i]))} }} }},\n')
    f.write('};\n')
print(len(names), 'emoji,', len(names) * 264 // 1024, 'KB; not in the font:', skipped, file=sys.stderr)
