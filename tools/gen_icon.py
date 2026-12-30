#!/usr/bin/env python3
"""Makes main/icon_data.c, the small watch in the middle of the QR codes, from docs/img/icon.svg.

  rsvg-convert -h 34 docs/img/icon.svg -o icon.png && tools/gen_icon.py icon.png main/icon_data.c
"""
import sys
from PIL import Image

im = Image.open(sys.argv[1]).convert('RGBA')
im = im.crop(im.getbbox())
white = Image.new('RGBA', im.size, 'white')          # it lies on the white of the code
im = Image.alpha_composite(white, im).convert('RGB')
data = []
for r, g, b in zip(*[iter(im.tobytes())] * 3):
    v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
    data += [v & 255, v >> 8]
with open(sys.argv[2], 'w') as f:
    f.write('/* Made by tools/gen_icon.py from docs/img/icon.svg: do not edit. */\n#include "lvgl.h"\n\n')
    f.write('static const uint8_t map[] = {\n')
    for i in range(0, len(data), 24):
        f.write('    ' + ','.join(map(str, data[i:i + 24])) + ',\n')
    f.write('};\n\nconst lv_image_dsc_t icon_watch = {\n    .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,\n')
    f.write(f'                .w = {im.width}, .h = {im.height}, .stride = {im.width * 2} }},\n    .data_size = sizeof(map), .data = map,\n}};\n')
print(im.size)
