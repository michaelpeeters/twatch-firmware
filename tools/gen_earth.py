#!/usr/bin/env python3
"""Generates main/earth.bin for face_earth.c: the Earth seen from above
19.6 N 8 E (orthographic), by day then by night, RGB565 little endian,
240 x 180 pixels (rows 60 to 239 of the screen).

    gen_earth.py DAY NIGHT main/earth.bin

Sources, NASA, public domain:
  DAY    Blue Marble 2002 (commons.wikimedia.org, Blue_Marble_2002.png)
  NIGHT  Black Marble 2016 (science.nasa.gov, BlackMarble_2016_01deg.jpg)
The view constants must match face_earth.c."""
import sys
import numpy as np
from PIL import Image, ImageEnhance

Image.MAX_IMAGE_PIXELS = None
W, Y0, Y1, CX, CY, R, LAT0, LON0, SS = 240, 60, 240, 120, 214, 150.0, 19.6, 8.0, 4

def load(path, bright, sat):
    im = Image.open(path).convert("RGB").resize((3840, 1920), Image.LANCZOS)
    im = ImageEnhance.Brightness(ImageEnhance.Color(im).enhance(sat)).enhance(bright)
    return np.asarray(im, dtype=np.float32)

def project(tex):
    ys, xs = np.mgrid[0:(Y1 - Y0) * SS, 0:W * SS]
    x = ((xs + .5) / SS - CX) / R
    y = (CY - ((ys + .5) / SS + Y0)) / R
    r2 = x * x + y * y
    z = np.sqrt(np.clip(1 - r2, 0, 1))
    p = np.radians(LAT0)
    lat = np.arcsin(np.clip(y * np.cos(p) + z * np.sin(p), -1, 1))
    lon = np.radians(LON0) + np.arctan2(x, z * np.cos(p) - y * np.sin(p))
    h, w, _ = tex.shape
    u = ((np.degrees(lon) + 180) % 360 / 360 * w).astype(int) % w
    v = np.clip(((90 - np.degrees(lat)) / 180 * h).astype(int), 0, h - 1)
    out = tex[v, u]
    ok = (r2 <= 1.0).astype(np.float32)[..., None]          # no black mixed in at the limb
    s = lambda a: a.reshape(Y1 - Y0, SS, W, SS, -1).sum((1, 3))
    return s(out * ok) / np.maximum(s(ok), 1)

def rgb565(a):
    a = np.clip(a, 0, 255)
    d = np.array([[0, 2], [3, 1]], np.float32)               # light dithering: smooth oceans
    d = np.tile(d, (a.shape[0] // 2, a.shape[1] // 2))[..., None] / 4
    r = np.minimum((a[..., 0:1] / 255 * 31 + d), 31).astype(np.uint16)
    g = np.minimum((a[..., 1:2] / 255 * 63 + d), 63).astype(np.uint16)
    b = np.minimum((a[..., 2:3] / 255 * 31 + d), 31).astype(np.uint16)
    return (r << 11 | g << 5 | b)[..., 0].astype("<u2").tobytes()

day = project(load(sys.argv[1], 1.25, 1.25))
night = load(sys.argv[2], 1.0, 1.0)
lum = night.max(2, keepdims=True)
light = np.clip((lum - 60) / 110, 0, 1)                      # city lights, warm
night = night * .55 * (1 - light) + light * np.array([255, 205, 120], np.float32) * np.clip(lum / 170, .5, 1)
open(sys.argv[3], "wb").write(rgb565(day) + rgb565(project(night)))
