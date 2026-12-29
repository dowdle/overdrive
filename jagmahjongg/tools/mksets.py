#!/usr/bin/env python3
"""The other tile sets, after KMahjongg's Classic (Robert Buchholz), Traditional (James L. Hammons) and Imperial Jade
(Eugene Trounev), GPL-2.0-or-later: art/NAME_tiles.png and art/NAME_lens.png, made like art/tiles.png and lens.png by mkart.py.
Suits are drawn pixel by pixel in the colours of the set, the rest is scaled down.  mksets.py [sheet]: only a contact sheet."""
import sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw
import mkart as A
from sheets import export, OUT, font
P = A.Path(__file__).resolve().parent.parent
STYLE = {
    'classic': dict(face=(232, 208, 178), rim=(96, 58, 36), back=((206, 172, 136), (170, 130, 94), (112, 66, 40)),
                    side=((176, 142, 108), (140, 102, 72), (82, 46, 28)), ink=(32, 24, 24), stick=((18, 112, 28),) * 3,
                    dot=((178, 126, 0),) * 3, core=(176, 24, 20), flower=(248, 214, 200), season=(214, 226, 200)),
    'traditional': dict(face=(250, 246, 234), rim=(84, 80, 96), back=((222, 216, 204), (160, 164, 184), (52, 72, 132)),
                        side=((186, 180, 172), (124, 128, 150), (34, 48, 96)), ink=(208, 16, 20),
                        stick=((16, 156, 28), (208, 16, 20), (36, 36, 44)), dot=((16, 156, 28), (208, 16, 20), (36, 36, 44)),
                        core=None, flower=(255, 232, 214), season=(222, 238, 252)),
    'jade': dict(face=(136, 14, 6), rim=(52, 0, 0), back=((112, 10, 4), (84, 4, 2), (48, 0, 0)), side=((92, 6, 2), (68, 2, 0), (36, 0, 0)),
                 ink=(255, 255, 255), stick=((255, 236, 220),) * 3, dot=((255, 236, 220),) * 3, core=None,
                 flower=(160, 30, 44), season=(112, 20, 72))}


def body(st, w, h, side):
    im = Image.new('RGBA', (w + side, h + side))
    d = ImageDraw.Draw(im)
    for i in range(side, 0, -1):
        d.rectangle((i, i, w - 1 + i, h - 1 + i), fill=st['side'][i - 1])
        d.line((i, h - 1 + i, w - 1 + i, h - 1 + i), fill=st['back'][i - 1])
    d.rectangle((0, 0, w - 1, h - 1), fill=st['face'])
    d.line((0, 0, w - 1, 0), fill=st['rim'])
    d.line((0, 0, 0, h - 1), fill=st['rim'])
    return im


def shrink(im, box, size, gain, flat=None):
    """like mkart.shrink, with the colours of the original or all in one colour"""
    w, h = im.size
    im = im.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)))
    p = Image.new('RGBA', im.size)
    p.putdata([(r * a // 255, g * a // 255, b * a // 255, a) for r, g, b, a in im.getdata()])
    out = Image.new('RGBA', size)
    out.putdata([(*(flat or tuple(min(255, c * 255 // a) for c in (r, g, b))), min(255, int(a * gain))) if a else (0, 0, 0, 0)
                 for r, g, b, a in p.resize(size, Image.BOX).getdata()])
    return out


def small(set_, name, src):
    st = STYLE[set_]
    jade, trad, classic = (set_ == n for n in ('jade', 'traditional', 'classic'))
    im = body(st, 18, 24, 3)
    d = ImageDraw.Draw(im)
    kind, n = name.split('_'); n = int(n)
    flat = (255, 244, 232) if jade else None
    ink = (36, 24, 24) if classic else st['ink']
    A.IVORY = st['face']
    G, R, B = 0, 1, 2
    if kind == 'CHARACTER':
        A.glyph(im, str(n), 2, 2, ink)
        im.alpha_composite(shrink(src, (.10, 0, .72, .32) if trad else (.33, 0, .97, .30) if classic else (.21, 0, .95, .32), (10, 7), 2.0, flat), (7, 1))
        im.alpha_composite(shrink(src, (.05, .31, .95, 1), (16, 14), 1.9 if jade else 1.6, flat), (1, 9))
    elif kind in ('BAMBOO', 'ROD') and n > 1:
        A.glyph(im, str(n), 1, 1, ink)
        three, two, L, M, Q = (8, 13, 18), (8, 16), 2, 7, 12
        if kind == 'BAMBOO':
            art = {2: [(M, y, 7, G) for y in two], 3: [(M, 8, 7, G), (L, 16, 7, G), (Q, 16, 7, G)],
                   4: [(L, 8, 7, B), (Q, 8, 7, G), (L, 16, 7, G), (Q, 16, 7, B)],
                   5: [(L, 8, 7, G), (Q, 8, 7, B), (L, 16, 7, B), (Q, 16, 7, G), (M, 12, 7, R)],
                   6: [(x, y, 7, G if y == 8 else B) for y in two for x in (L, M, Q)],
                   7: [(M, 2, 5, R)] + [(x, y, 7, G if x != M else B) for y in two for x in (L, M, Q)],
                   8: [(x, y, 7, G if y == 8 else B) for y in two for x in (1, 5, 10, 14)],
                   9: [(x, y, 5, c) for x, c in ((L, G), (M, R), (Q, B)) for y in three]}[n]
            for x, y, h, c in art:
                col = st['stick'][c]
                d.rectangle((x, y, x + 2, y + h - 1), fill=col)
                d.line((x + 1, y + 1, x + 1, y + h - 2), fill=st['face'] if jade else tuple((v + 2 * 235) // 3 for v in col))
                im.putpixel((x + 1, y + h // 2), col + (255,))
        else:
            art = {2: [(6, 9, 5, G), (6, 17, 5, B)], 3: [(12, 6, 5, B), (7, 12, 5, R), (2, 18, 5, G)],
                   4: [(2, 9, 5, B), (11, 9, 5, G), (2, 17, 5, G), (11, 17, 5, B)],
                   5: [(1, 8, 5, B), (12, 8, 5, G), (1, 18, 5, G), (12, 18, 5, B), (7, 13, 5, R)],
                   6: [(x, y, 5, c) for x in (3, 10) for y, c in ((7, G), (12, R), (17, R))],
                   7: [(6, 1, 4, G), (9, 5, 4, G), (13, 9, 4, G)] + [(x, y, 4, R) for x in (3, 9) for y in (13, 18)],
                   8: [(x, y, 4, B) for x in (6, 12) for y in (2, 7, 12, 17)],
                   9: [(x, y, 5, c) for x in (1, 6, 11) for y, c in ((8, G), (13, R), (18, B))]}[n]
            for x, y, s, c in art:
                col = st['dot'][c]
                A.dot(im, x, y, s, col)
                m = st['core'] or (st['face'] if jade else tuple((v + 255) // 2 for v in col))
                if s == 5: d.rectangle((x + 2, y + 1, x + 2, y + 3), fill=m); d.rectangle((x + 1, y + 2, x + 3, y + 2), fill=m)
                else: d.rectangle((x + 1, y + 1, x + 2, y + 2), fill=m)
    elif kind == 'BAMBOO':                                                # the bird
        im.alpha_composite(shrink(src, (.03, 0, .97, 1), (14, 20), 1.7, flat), (3, 3))
        d.rectangle((1, 1, 5, 7), fill=st['face']); d.rectangle((13, 1, 17, 7), fill=st['face']) if not jade else None
        A.glyph(im, '1', 1, 1, ink)
    elif kind == 'ROD':
        c = [st['dot'][i] for i in (G, R, B)]
        d.ellipse((2, 8, 15, 21), fill=c[G]); d.ellipse((4, 10, 13, 19), fill=st['face']); d.ellipse((5, 11, 12, 18), fill=st['core'] or c[R])
        d.ellipse((7, 13, 10, 16), fill=st['face'] if jade else c[G])
        A.glyph(im, '1', 1, 1, ink)
    elif kind == 'WIND':
        im.alpha_composite(shrink(src, (.0, .10, .97, 1), (15, 18), 2.2 if classic else 1.8, (70, 66, 80) if classic else flat), (2, 5))
        x = 12 if trad else 1
        d.rectangle((x, 1, x + 5, 7), fill=st['face'])
        A.glyph(im, 'NSEW'[n - 1], x + (1 if trad else 0), 1, ink)
    elif kind == 'DRAGON':
        if jade and n == 1:
            for i in (0, 2): d.rectangle((3 + i, 3 + i, 14 - i, 20 - i), outline=flat)
        else:
            im.alpha_composite(shrink(src, (.0, .0, 1, 1), (16, 22), 1.7, flat), (1, 1))
    else:
        tint = st['flower' if kind == 'FLOWER' else 'season']
        d.rectangle((1, 1, 17, 23), fill=tint)
        box = (.0, .0, 1, .70) if trad else (.0, .18 if kind == 'FLOWER' else .0, 1, 1) if classic else (.03, 0, .97, 1)
        im.alpha_composite(shrink(src, box, (16, 14 if trad else 16 if classic else 21), 1.5, flat), (1, 8 if trad or classic else 2))
        if jade: d.rectangle((1, 1, 17, 7), fill=tint) if kind == 'SEASON' else d.rectangle((11, 1, 16, 7), fill=tint)
        A.glyph(im, str(n), 12 if kind == 'FLOWER' else 2, 1, ink)
    return im


def large(set_, name, src):
    st = STYLE[set_]
    im = Image.new('RGBA', (40, 52), (255, 208, 40, 255))
    im.paste(body(st, 36, 48, 0), (2, 2))
    d = ImageDraw.Draw(im)
    if name[:4] in ('FLOW', 'SEAS'):
        d.rectangle((3, 3, 36, 48), fill=st['flower' if name[0] == 'F' else 'season'])
    if set_ == 'jade' and name == 'DRAGON_1':
        for i in (0, 1, 3): d.rectangle((8 + i, 8 + i, 31 - i, 43 - i), outline=(255, 244, 232))
    im.alpha_composite(shrink(src, (0, 0, 1, 1), (34, 45), 1.35, (255, 250, 244) if set_ == 'jade' else None), (3, 4))
    return im


def make(set_):
    art = export(set_)
    blank = Image.new('RGBA', (220, 290))
    faces = [small(set_, n, art.get(n, blank)) for n in A.IDS]
    big = [large(set_, n, art.get(n, blank)) for n in A.IDS]
    im = Image.new('RGB', (21 * 84 + 24, 700), (0, 84, 34))
    ImageDraw.Draw(im).text((14, 12), set_, font=font, fill='white')
    for i in range(42):
        x, y = 14 + i % 21 * 84, i // 21
        t = faces[i].resize((84, 108), Image.NEAREST); im.paste(t, (x, 60 + y * 112), t)
        im.paste(big[i].resize((80, 104), Image.NEAREST), (x, 290 + y * 108))
    if 'sheet' not in sys.argv:
        light = (.80, .85, .90, .95, 1) if set_ == 'jade' else (.87, .91, .94, .97, 1)
        sets = [dict(light=v) for v in light] + [dict(tint=(255, 176, 0)), dict(tint=(0, 160, 255))]
        t, b = Image.new('RGBA', (24, 27 * 42 * 7)), Image.new('RGBA', (40, 52 * 42))
        for i in range(42):
            for s, how in enumerate(sets): t.paste(A.variant(faces[i], **how), (0, 27 * (s * 42 + i)))
            b.paste(big[i], (0, 52 * i))
        t.save(P / f'art/{set_}_tiles.png'); b.save(P / f'art/{set_}_lens.png')
    return im.crop((0, 0, im.width, 512))


if __name__ == '__main__':
    ims = [make(s) for s in STYLE]
    out = Image.new('RGB', (ims[0].width, 512 * 3))
    for i, im in enumerate(ims): out.paste(im, (0, 512 * i))
    out.save(OUT / 'new-tile-sets.png')
