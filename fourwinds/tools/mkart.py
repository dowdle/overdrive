#!/usr/bin/env python3
"""The pictures, from JagJongg's art (../jagmahjongg, tiles after KMahjongg, GPL-2.0-or-later) and new small tiles.
build/tiles.bin: 3 sets (normal, chosen, coach) of 42, 24 x 27; lens.bin: 34 of 40 x 52; small.bin: 3 sets (thrown, laid open,
just thrown) of 34 + back, 16 x 15 with 12 used; logo.bin 240 x 60, winds.bin 240 x 40; pointer.bin 20 x 26"""
import importlib.util, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
sys.dont_write_bytecode = True
P = Path(__file__).resolve().parent.parent; J = P.parent / 'jagmahjongg'; B = P / 'build'
spec = importlib.util.spec_from_file_location('jagart', J / 'tools/mkart.py'); jag = importlib.util.module_from_spec(spec); spec.loader.exec_module(jag)
DIGIT = {'1': '00100 01100 00100 00100 00100 00100 01110', '2': '01110 10001 00001 00110 01000 10000 11111', '3': '01110 10001 00001 00110 00001 10001 01110',
         '4': '00010 00110 01010 10010 11111 00010 00010', '5': '11111 10000 11110 00001 00001 10001 01110', '6': '00110 01000 10000 11110 10001 10001 01110',
         '7': '11111 00001 00010 00100 01000 01000 01000', '8': '01110 10001 10001 01110 10001 10001 01110', '9': '01110 10001 10001 01111 00001 00010 01100',
         'N': '10001 11001 11001 10101 10011 10011 10001', 'S': '01111 10000 10000 01110 00001 00001 11110', 'E': '11111 10000 10000 11110 10000 10000 11111',
         'W': '10001 10001 10001 10101 10101 11011 10001', 'G': '01110 10001 10000 10111 10001 10001 01110', 'R': '11110 10001 10001 11110 10100 10010 10001'}
RED, GREEN, BLUE, INK = (200, 20, 16), (0, 120, 40), (20, 60, 190), (24, 24, 30)


def raw(im):
    a = np.asarray(im.convert('RGBA')).astype(int)
    v = a[..., 0] >> 3 << 11 | a[..., 2] >> 3 << 6 | a[..., 1] >> 2
    v[(v == 0) & (a[..., 3] > 127)] = 1
    v[a[..., 3] < 128] = 0
    return v.astype('>u2').tobytes()


def small(f, paper):
    im = Image.new('RGBA', (16, 15)); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 11, 14), fill=(60, 50, 30)); d.rectangle((0, 0, 10, 13), fill=paper); d.line((0, 0, 10, 0), fill=(120, 100, 70)); d.line((0, 0, 0, 13), fill=(120, 100, 70))
    def ch(c, x, y, col, bold=True):
        for j, r in enumerate(DIGIT[c].split()):
            for i, v in enumerate(r):
                if v == '1':
                    im.putpixel((x + i, y + j), (*col, 255))
                    if bold: im.putpixel((x + i + 1, y + j), (*col, 255))
    if f == 34:                                               # the back
        d.rectangle((1, 1, 9, 12), fill=(30, 120, 60)); d.rectangle((3, 3, 7, 10), outline=(90, 180, 110)); return im
    if f < 27:
        col = (RED, GREEN, BLUE)[f // 9]; ch(str(f % 9 + 1), 3, 2, col)
        if f < 9: d.line((2, 10, 9, 10), fill=RED); d.line((2, 12, 9, 12), fill=RED); d.line((4, 10, 4, 12), fill=RED); d.line((7, 10, 7, 12), fill=RED)
        elif f < 18:
            for x in (3, 5, 7): d.line((x, 10, x, 12), fill=GREEN)
        else:
            for x in (2, 6): d.rectangle((x, 10, x + 2, 12), fill=BLUE); im.putpixel((x + 1, 11), (*paper, 255))
    elif f < 31: ch('NSEW'[f - 27], 3, 4, INK)
    elif f == 31: d.rectangle((2, 2, 8, 11), outline=BLUE); d.rectangle((3, 3, 7, 10), outline=BLUE)
    else:
        col = GREEN if f == 32 else RED; d.rectangle((1, 1, 10, 13), fill=col); ch('GR'[f - 32], 3, 4, (255, 255, 255))
    return im


B.mkdir(exist_ok=True)
t = Image.open(J / 'art/tiles.png').convert('RGBA'); n = 27 * 42
(B / 'tiles.bin').write_bytes(b''.join(raw(t.crop((0, s * n, 24, s * n + n))) for s in (4, 5, 6)))
(B / 'lens.bin').write_bytes(raw(Image.open(J / 'art/lens.png').crop((0, 0, 40, 52 * 34))))
sm = [small(f, p) for p in ((250, 244, 224), (255, 214, 150), (255, 250, 90)) for f in range(35)]
(B / 'small.bin').write_bytes(b''.join(map(raw, sm)))
(B / 'logo.bin').write_bytes(raw(Image.open(J / 'art/logo.png')))
w = jag.banner('Four Winds', 240, 40, 32); (B / 'winds.bin').write_bytes(raw(w))
arrow = ('X', 'XX', 'X.X', 'X..X', 'X...X', 'X....X', 'X.....X', 'X......X', 'X.......X', 'X........X', 'X.....XXXXX', 'X..X..X', 'X.X X..X', 'XX  X..X', 'X    X..X', '     X..X', '      XX')
p = Image.new('RGBA', (20, 26))
for y, r in enumerate(arrow):
    for x, c in enumerate(r):
        if c != ' ': p.putpixel((x, y), (16, 16, 16, 255) if c == 'X' else (255, 255, 255, 255))
(B / 'pointer.bin').write_bytes(raw(p))
s = Image.new('RGBA', (35 * 14, 3 * 17), (0, 90, 40, 255))
for i, im in enumerate(sm): s.alpha_composite(im, (i % 35 * 14, i // 35 * 17))
s.resize((s.width * 3, s.height * 3), 0).save(B / 'small.png')
a = ['; made by tools/mkart.py', '\t.data']
for f in ('tiles', 'lens', 'small', 'logo', 'winds', 'pointer', 'scene', 'hours'): a += ['\t.phrase', f'\t.globl _{f}_pix', f'\t.globl {f}_pix', f'_{f}_pix:', f'{f}_pix:', f'\t.incbin "build/{f}.bin"']
(P / 'pictures.s').write_text('\n'.join(a) + '\n')
