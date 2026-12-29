#!/usr/bin/env python3
"""themes/NAME.py -> build/NAME_sprites.bin, NAME_beam.bin, logo.bin, build/tables.h and build/preview.png.
Order of the 16 x 16 pictures: see the F_ names written to tables.h."""
import importlib.util, math, random, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
P = Path(__file__).resolve().parent.parent; B = P / 'build'
FONT = '/usr/share/fonts/google-noto/NotoSerif-SemiCondensedBold.ttf'


def drawing(t, art, change={}):
    im = Image.new('RGBA', (16, 16)); rows = art.split()
    assert len(rows) == 16 and all(len(r) == 8 for r in rows), art
    for y, r in enumerate(rows):
        for x, c in enumerate(r + r[::-1]):
            if c != '.':
                im.putpixel((x, y), t.COLOURS[change.get(c, c)] + (255,))
    return im


def turned(im, d):
    """d sixteenths of a turn clockwise; each pixel takes the colour that fills most of it"""
    if d % 4 == 0:
        return im.rotate(-90 * (d // 4))
    big = np.asarray(im.resize((128, 128), Image.NEAREST).rotate(-22.5 * d, Image.NEAREST))
    out = np.zeros((16, 16, 4), np.uint8)
    for y in range(16):
        for x in range(16):
            c, n = np.unique(big[y * 8:y * 8 + 8, x * 8:x * 8 + 8].reshape(-1, 4), axis=0, return_counts=True)
            solid = c[:, 3] > 0
            if n[solid].sum() >= 30:
                out[y, x] = c[solid][n[solid].argmax()]
    return Image.fromarray(out, 'RGBA')


def blast(i, colours):
    im = Image.new('RGBA', (16, 16)); d = ImageDraw.Draw(im); r = random.Random(7)
    if i < 2:
        s = 3 + i * 2
        d.ellipse((8 - s, 8 - s, 7 + s, 7 + s), fill=colours[0]); d.ellipse((10 - s, 10 - s, 5 + s, 5 + s), fill=(255, 255, 255))
    for k in range(18):
        a, v = k * .7 + r.random(), r.uniform(.5, 1) * (2.5 + i * 1.5)
        x, y = int(8 + math.cos(a) * v), int(8 + math.sin(a) * v); s = 1 if i < 4 else 0
        d.rectangle((x, y, x + s, y + s), fill=colours[(k + i) % len(colours)])
    return im


def icon(t):
    """the colours of the small ship; never that of a star, which would rub it out"""
    out = []
    for r in t.ICON.split():
        for c in r + r[::-1]:
            v = 0 if c == '.' else colour(t.COLOURS[c]) or 1
            out.append(v ^ 1 if v in [colour(s) for s in t.STARS] else v)
    assert len(out) == 100
    return out


def beam(t, phase):
    im = Image.new('RGBA', (64, 96))
    for y in range(96):                                    # the queen is above; half as wide as beam_half() in game.c
        half = 4 + y // 4
        c = t.BEAM[(y // 4 - phase) % 3]
        for x in range(32 - half, 32 + half):
            if x in (32 - half, 31 + half) or (y - phase * 2) % 6 < 2 or (x + y) % 4 == 0:
                im.putpixel((x, y), c + (255,))
    return im


def big_ship(t, frame, left):
    """96 x 54, the nose to the right, drawn on 64 x 36 and eight times as large"""
    Z = 12; im = Image.new('RGBA', (64 * Z, 36 * Z)); d = ImageDraw.Draw(im); c = t.BIG
    def poly(col, *p, both=True):
        for flip in (0, 1)[:1 + both]:
            d.polygon([(int(x * Z), int((36 - y if flip else y) * Z)) for x, y in p], fill=c[col] if isinstance(col, str) else col)
    for k, col in enumerate(c['fire']):                                    # two engines
        n = (11, 7, 4)[k] - frame * (3, 2, 1)[k]; w = 2.6 - k * .8
        poly(col, (12, 14.5 - w), (12 - n, 14.5), (12, 14.5 + w))
    poly('mid', (40, 14), (25, 3), (12, 1), (15, 14))                      # wings
    poly('light', (40, 14), (25, 3), (12, 1), (12.6, 3), (24, 5), (36, 14))
    poly('red', (22, 6.5), (14, 5.5), (14.6, 9), (27, 10.5))
    poly('dark', (10, 0), (24, 0), (24, 1.6), (10, 1.6)); poly('red', (24, 0), (27, .8), (24, 1.6))
    poly('dark', (11, 11.5), (19, 11.5), (19, 17), (11, 17))               # engines
    poly('mid', (63, 18), (48, 13.6), (24, 11.6), (15, 13.5), (15, 22.5), (24, 24.4), (48, 22.4), both=False)
    poly('light', (63, 18), (48, 13.6), (24, 11.6), (15, 13.5), (15, 18), both=False)
    poly('red', (57, 16.2), (52, 14.8), (52, 21.2), (57, 19.8), both=False)
    d.ellipse([v * Z for v in (32, 14.4, 47, 21.6)], fill=c['glass']); d.ellipse([v * Z for v in (36, 15.3, 44, 17.6)], fill=c['shine'])
    for x in (20, 26):
        d.line([(x * Z, 13 * Z), (x * Z, 23 * Z)], fill=c['dark'], width=Z // 2)
    a = np.asarray(im).astype(float).reshape(54, 8, 96, 8, 4); w = a[..., 3:] / 255; full = w.sum((1, 3))
    out = np.zeros((54, 96, 4)); out[..., :3] = (a[..., :3] * w).sum((1, 3)) / np.maximum(full, 1); out[..., 3] = (full[..., 0] >= 32) * 255
    im = Image.fromarray(out.round().astype(np.uint8), 'RGBA')
    return im.transpose(Image.FLIP_LEFT_RIGHT) if left else im


LETTER = {'R': '11110 10001 10001 11110 10100 10010 10001', 'W': '10001 10001 10001 10101 10101 11011 10001', 'S': '01111 10000 10000 01110 00001 00001 11110',
          '1': '00100 01110 01110 01110 11111 11111 10101'}


def capsule(t, letter, colour_, k):
    im = Image.new('RGBA', (16, 16)); d = ImageDraw.Draw(im); edge = (255, 255, 255) if k else tuple(v * 2 // 3 for v in colour_)
    d.rounded_rectangle((0, 2, 15, 13), 5, fill=colour_, outline=edge); d.rounded_rectangle((3, 3, 12, 12), 2, fill=(10, 10, 40))
    for y, r in enumerate(LETTER[letter].split()):
        for x, c in enumerate(r):
            if c == '1': im.putpixel((5 + x + (letter != 'W' and 0), 4 + y), (255, 255, 255))
    return im


def shield(t, wide, k):
    """48 x 32, around one ship or two"""
    im = Image.new('RGBA', (48, 32)); a, b = (22, 14.5) if wide else (14, 14.5)
    for y in range(32):
        for x in range(48):
            r = math.hypot((x - 23.5) / a, (y - 15.5) / b); w = math.atan2(y - 15.5, x - 23.5)
            if .90 < r <= 1.02 and math.sin(w * 6 + k * math.pi) > -.75:
                im.putpixel((x, y), t.COLOURS['C' if math.sin(w * 6 + k * math.pi) > .2 else 'B'] + (255,))
    return im


def boss(t, frame, hit):
    """the Hive Mother, 64 x 56, head down; drawn eight times as large. hit: how much white is mixed in"""
    Z = 8; im = Image.new('RGBA', (64 * Z, 56 * Z)); d = ImageDraw.Draw(im); c = t.BOSS
    def poly(col, *p):
        for flip in (0, 1): d.polygon([(int((64 - x if flip else x) * Z), int(y * Z)) for x, y in p], fill=c[col])
    def oval(col, x0, y0, x1, y1, both=False):
        for flip in (0, 1)[:1 + both]:
            a, b = (64 - x1, 64 - x0) if flip else (x0, x1); d.ellipse([v * Z for v in (a, y0, b, y1)], fill=c[col])
    def leg(*p):
        for flip in (0, 1): d.line([((64 - x if flip else x) * Z, y * Z) for x, y in p], fill=c['leg'], width=int(1.7 * Z), joint='curve')
    s = frame * 2
    leg((24, 24), (12, 26 + s), (5, 36 - s)); leg((24, 30), (13, 36 - s), (9, 47 + s)); leg((26, 34), (18, 43 + s), (17, 53 - s))
    if frame: poly('wing', (28, 22), (14, 4), (3, 6), (1, 14), (8, 22), (24, 28)); poly('vein', (27, 22), (12, 8), (6, 10), (24, 24))
    else: poly('wing', (28, 22), (10, 9), (1, 15), (2, 24), (10, 28), (24, 28)); poly('vein', (27, 23), (9, 14), (5, 18), (24, 26))
    oval('dark', 19, 0, 45, 32); oval('body', 20.5, 1, 43.5, 30)                                      # hind part, rings on it
    for y, w in ((6, 9), (13, 11), (20, 11)): d.chord([(32 - w) * Z, (y - 3) * Z, (32 + w) * Z, (y + 4) * Z], 0, 180, fill=c['ring'])
    oval('shine', 25, 3, 31, 9)
    oval('dark', 21, 24, 43, 41); oval('chest', 22.4, 25, 41.6, 39.6); oval('shine', 26, 27, 31, 31)
    poly('dark', (28, 47), (23, 55), (27, 53), (31, 49)); oval('dark', 21.5, 34, 42.5, 51); oval('head', 23, 35, 41, 49.6)  # jaws, head
    oval('eye', 22.5, 38, 30, 46.5, True); oval('pupil', 25, 41, 28.4, 45.5, True); oval('white', 24.4, 39.4, 26.8, 41.6, True)
    for x in (27, 32, 37): d.polygon([(int((x + a) * Z), int(b * Z)) for a, b in ((-2.6, 37), (0, 31.5), (2.6, 37))], fill=c['crown'])
    a = np.asarray(im).astype(float).reshape(56, Z, 64, Z, 4); w = a[..., 3:] / 255; full = w.sum((1, 3))
    out = np.zeros((56, 64, 4)); out[..., :3] = (a[..., :3] * w).sum((1, 3)) / np.maximum(full, 1); out[..., 3] = (full[..., 0] >= Z * Z / 2) * 255
    out[..., :3] += (255 - out[..., :3]) * hit
    return Image.fromarray(out.round().astype(np.uint8), 'RGBA')


def raw(im):
    a = np.asarray(im.convert('RGBA')).astype(int)
    v = a[..., 0] >> 3 << 11 | a[..., 2] >> 3 << 6 | a[..., 1] >> 2
    v[(v == 0) & (a[..., 3] > 127)] = 1                   # 0 is see-through
    v[a[..., 3] < 128] = 0
    return v.astype('>u2').tobytes()


def colour(c): return c[0] >> 3 << 11 | c[2] >> 3 << 6 | c[1] >> 2


def theme(name):
    spec = importlib.util.spec_from_file_location(name, P / f'themes/{name}.py')
    t = importlib.util.module_from_spec(spec); spec.loader.exec_module(t)
    pics = [turned(drawing(t, art[f], how), d) for art, how in ((t.BEETLE, {}), (t.WASP, {}), (t.QUEEN, {}), (t.QUEEN, t.HURT))
            for f in (0, 1) for d in range(16)]
    names = {'BUG': 0, 'SPIN': len(pics), 'CAPTIVE': len(pics) + 16}
    pics += [turned(drawing(t, t.SHIP[0], how), d) for how in ({}, t.CAPTIVE) for d in range(16)]
    names['SHIP'] = len(pics); pics += [drawing(t, a) for a in t.SHIP]
    names['SHOT'] = len(pics); pics += [turned(drawing(t, t.SHOT), k) for k in range(16)]
    names['ENEMY_SHOT'] = len(pics); pics += [drawing(t, t.ENEMY_SHOT)]
    names['BOLT'] = len(pics); pics += [turned(drawing(t, t.SHOT), 4)]
    names['BLAST'] = len(pics); pics += [blast(i, [t.COLOURS[c] for c in 'YORW']) for i in range(6)]
    names['CAPSULE'] = len(pics)
    pics += [capsule(t, l, t.COLOURS[c], k) for l, c in ('RR', 'WB', 'SC', '1G') for k in (0, 1)]
    names['SHIELD_AT'] = len(pics) * 512
    rings = [shield(t, w, k) for w in (0, 1) for k in (0, 1)]
    (B / f'{name}_sprites.bin').write_bytes(b''.join(map(raw, pics + rings)))
    mother = [boss(t, f, h) for h in (0, .6) for f in (0, 1)]
    (B / f'{name}_boss.bin').write_bytes(b''.join(map(raw, mother)))
    (B / f'{name}_beam.bin').write_bytes(b''.join(raw(beam(t, i)) for i in range(3)))
    big = [big_ship(t, f, left) for left in (0, 1) for f in (0, 1)]
    (B / f'{name}_big.bin').write_bytes(b''.join(map(raw, big)))
    sheet = Image.new('RGBA', (16 * 18, 18 * ((len(pics) + 15) // 16) + 200), (0, 0, 0, 255))
    for i, im in enumerate(pics):
        sheet.alpha_composite(im, (i % 16 * 18 + 1, i // 16 * 18 + 1))
    for i in range(3):
        sheet.alpha_composite(beam(t, i), (i * 70, sheet.height - 198))
    sheet.alpha_composite(big[0], (190, sheet.height - 198)); sheet.alpha_composite(big[3], (190, sheet.height - 144))
    for i, im in enumerate(mother[:3]): sheet.alpha_composite(im, (i * 66, sheet.height - 94))
    for i, im in enumerate(rings): sheet.alpha_composite(im, (200 + i % 2 * 44, sheet.height - 94 + i // 2 * 40))
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(B / 'preview.png')
    return t, names


def logo(t, text):
    m = Image.new('L', (256, 56)); f = ImageFont.truetype(FONT, 46)
    ImageDraw.Draw(m).text((128, 24), text, font=f, fill=255, anchor='mm')
    on = np.asarray(m) > 110; im = Image.new('RGBA', (256, 56)); top, low, edge = t.LOGO
    for y in range(56):
        k = min(1, max(0, (y - 8) / 34))
        for x in range(256):
            if on[y, x]:
                im.putpixel((x, y), tuple(int(a + (b - a) * k) for a, b in zip(top, low)) + (255,))
            elif on[max(0, y - 2):y + 3, max(0, x - 2):x + 3].any():
                im.putpixel((x, y), edge + (255,))
    return im


if __name__ == '__main__':
    B.mkdir(exist_ok=True)
    t, names = theme('bugs')
    (B / 'logo.bin').write_bytes(raw(logo(t, 'JagSwarm')))
    h = ['/* made by tools/mkart.py */', '#include <stdint.h>'] + [f'#define F_{k} {v}' for k, v in names.items()]
    h += ['#ifdef TABLES', 'const int16_t sine[256] = { ' + ', '.join(str(round(256 * math.sin(i * math.pi / 128))) for i in range(256)) + ' };',
          'const uint8_t arc[33] = { ' + ', '.join(str(round(math.atan(i / 32) * 128 / math.pi)) for i in range(33)) + ' };',
          f'const uint16_t star_colour[{len(t.STARS)}] = {{ ' + ', '.join(hex(colour(c)) for c in t.STARS) + ' };',
          'const uint16_t bugs_icon[100] = { ' + ', '.join(map(hex, icon(t))) + ' };', '#endif', 'extern const uint16_t bugs_icon[100];',
          'extern const int16_t sine[256];', 'extern const uint8_t arc[33];', f'extern const uint16_t star_colour[{len(t.STARS)}];']
    (B / 'tables.h').write_text('\n'.join(h) + '\n')
