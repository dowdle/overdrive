#!/usr/bin/env python3
"""The landscape behind the lessons, drawn from scratch: build/scene.bin, 320 x 240, one byte a pixel (0-47 sky from top to bottom,
48-63 far hills, 64-79 near hills, 80-87 bamboo, 88 bar, 89 its edge), and build/hours.bin: 10 palettes of 128 colours, one for
each lesson from dawn to night (96-127 unused; the sun is drawn by scene.c with colours 90, 91). Dark enough for white text."""
import math, random, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
B = Path(__file__).resolve().parent.parent / 'build'; random.seed(9)
Z = 4; W, H = 320, 240
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16


def ridge(base, waves):
    ph = [random.random() * 6.28 for _ in waves]
    return [base + sum(a * math.sin(x / l + p) for (a, l), p in zip(waves, ph)) for x in range(W)]


def mask(draw):
    im = Image.new('L', (W * Z, H * Z)); draw(ImageDraw.Draw(im)); return np.asarray(im.resize((W, H), Image.BOX)) > 127


def pagoda(d, x, y, s):                       # foot at x, y
    for k in range(4):
        w = s * (1.25 - k * .2); h = s * .62; t = y - k * h
        d.rectangle([(x - w * .55) * Z, (t - h) * Z, (x + w * .55) * Z, t * Z], fill=255)
        r = t - h
        d.polygon([(a * Z, b * Z) for a, b in ((x - w * 1.05, r + 1), (x - w * .9, r + 1.2), (x + w * .9, r + 1.2), (x + w * 1.05, r + 1), (x + w * .5, r - s * .22), (x - w * .5, r - s * .22))], fill=255)
    d.line([x * Z, (y - 4 * s * .62) * Z, x * Z, (y - 4 * s * .62 - s * .75) * Z], fill=255, width=Z)


def bamboo(d, x, top, lean, side):
    n = 9; pts = [(x + lean * (k / n) ** 2, 240 - (240 - top) * k / n) for k in range(n + 1)]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        d.line([x0 * Z, (y0 - 1) * Z, x1 * Z, (y1 + 1) * Z], fill=255, width=int(3.2 * Z)); d.line([(x1 - 2.4) * Z, y1 * Z, (x1 + 2.4) * Z, y1 * Z], fill=255, width=Z)
    for (px, py) in pts[4:]:
        for _ in range(4):
            a = random.uniform(.15, 1.1); l = random.uniform(11, 19); s = random.choice((side, side, -side)); ex, ey = px + s * l * math.cos(a), py + l * math.sin(a)
            mx, my = (px + ex) / 2, (py + ey) / 2; nx, ny = -(ey - py) / l * 1.7, (ex - px) / l * 1.7
            d.polygon([(px * Z, py * Z), ((mx + nx) * Z, (my + ny) * Z), (ex * Z, ey * Z), ((mx - nx) * Z, (my - ny) * Z)], fill=255)


yy, xx = np.mgrid[0:H, 0:W]; dither = BAYER[yy % 4, xx % 4]
img = np.clip((yy - 21) / 160 * 47 + dither, 0, 47).astype(int)
far = np.array(ridge(166, ((9, 38), (5, 17), (2, 7)))); near = np.array(ridge(194, ((8, 52), (4, 21), (1.2, 6))))
m = yy > far[xx]; img[m] = 48 + np.clip((yy - far[xx]) / 45 * 15 + dither, 0, 15).astype(int)[m]
px = 246; pm = mask(lambda d: pagoda(d, px, near[px] + 2, 13)); img[pm] = 64
m = yy > near[xx]; img[m] = 64 + np.clip((yy - near[xx]) / 46 * 15 + dither, 0, 15).astype(int)[m]
def stems(d):
    for a in ((8, 98, 7, 1), (20, 122, 9, 1), (31, 160, 8, 1), (312, 92, -8, -1), (299, 128, -9, -1)): bamboo(d, *a)
img[mask(stems)] = 80
img[:20] = 88; img[20] = 89
# hour: sky top, sky bottom, far hills, near hills, bamboo, sun, its glow
HOURS = [((46, 34, 74), (138, 78, 74), (74, 48, 76), (34, 30, 48), (18, 20, 28), (236, 150, 96)),
         ((40, 58, 104), (134, 98, 92), (66, 68, 92), (28, 44, 50), (12, 28, 28), (240, 180, 110)),
         ((26, 72, 116), (92, 118, 122), (48, 86, 96), (22, 58, 50), (8, 34, 26), (244, 212, 140)),
         ((18, 76, 124), (74, 124, 128), (38, 92, 94), (18, 66, 46), (6, 38, 22), (250, 232, 170)),
         ((14, 78, 126), (62, 122, 124), (32, 94, 86), (16, 70, 40), (6, 40, 18), (252, 240, 190)),
         ((22, 70, 116), (92, 116, 102), (52, 88, 78), (26, 62, 38), (10, 36, 18), (250, 226, 150)),
         ((48, 56, 98), (138, 98, 62), (84, 70, 66), (44, 48, 36), (20, 28, 18), (250, 196, 96)),
         ((56, 32, 80), (150, 66, 44), (88, 42, 58), (42, 26, 38), (20, 16, 22), (246, 134, 60)),
         ((26, 22, 66), (92, 46, 92), (50, 32, 72), (24, 20, 42), (12, 12, 24), (208, 196, 190)),
         ((8, 12, 40), (36, 46, 92), (22, 32, 66), (10, 20, 38), (4, 10, 20), (214, 222, 236))]
def rgb(c): r, g, b = (max(0, min(255, int(v))) for v in c); return (r >> 3) << 11 | (b >> 3) << 6 | g >> 2
def mix(a, b, t): return tuple(p + (q - p) * t for p, q in zip(a, b))
pal = []
for top, low, f, n, b, sun in HOURS:
    p = [0] * 128
    for i in range(48): p[i] = rgb(mix(top, low, i / 47))
    for i in range(16): p[48 + i] = rgb(mix(f, mix(f, low, .45), i / 15)); p[64 + i] = rgb(mix(n, mix(n, (0, 0, 0), .5), i / 15))
    for i in range(8): p[80 + i] = rgb(b)
    p[88] = rgb((8, 24, 16)); p[89] = rgb(mix(low, (255, 255, 255), .15)); p[90] = rgb(mix(sun, top, .25)); p[91] = rgb(mix(sun, mix(top, low, .5), .62))
    pal.append(p)
(B / 'scene.bin').write_bytes(img.astype('u1').tobytes()); (B / 'hours.bin').write_bytes(np.array(pal).astype('>u4').tobytes())
