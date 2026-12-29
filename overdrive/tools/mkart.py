#!/usr/bin/env python3
"""build/back.bin: the winter night, 320 x 240; build/cards.bin: the cartridges with their labels, 128 x 100, then the
same small and darker, 76 x 60; pointer.bin"""
import importlib.util, math, random, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
sys.dont_write_bytecode = True
P = Path(__file__).resolve().parent.parent; B = P / 'build'; random.seed(12); W, H, Z = 320, 240, 4
spec = importlib.util.spec_from_file_location('jagart', P.parent / 'jagmahjongg/tools/mkart.py'); jag = importlib.util.module_from_spec(spec); spec.loader.exec_module(jag)
def raw(im, clear=False):
    a = np.asarray(im.convert('RGBA')).astype(int); v = a[..., 0] >> 3 << 11 | a[..., 2] >> 3 << 6 | a[..., 1] >> 2; v[v == 0] = 1
    if clear: v[a[..., 3] < 128] = 0
    return v.astype('>u2').tobytes()
BAYER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + .5) / 16 - .5
def dither(im):
    a = np.asarray(im.convert('RGB')).astype(float); y, x = np.mgrid[0:a.shape[0], 0:a.shape[1]]; return Image.fromarray(np.clip(a + (BAYER[y % 4, x % 4] * 7)[..., None], 0, 255).astype('u1'))
im = Image.new('RGB', (W * Z, H * Z)); d = ImageDraw.Draw(im)
for y in range(H * Z):
    t = min(1, y / (H * Z * .82)); d.line((0, y, W * Z, y), fill=tuple(int(a + (b - a) * t ** 1.3) for a, b in zip((8, 14, 44), (62, 82, 128))))
lay = Image.new('RGB', im.size); e = ImageDraw.Draw(lay)
for k in range(3):
    pts = [(x * Z, (46 + k * 13 + 9 * math.sin(x / 41 + k * 1.7) + 5 * math.sin(x / 17 + k)) * Z) for x in range(-4, 325, 4)]
    e.polygon(pts + [(x, y - (26 + 6 * k) * Z) for x, y in reversed(pts)], fill=((8, 54, 46), (10, 40, 58), (26, 28, 62))[k])
im = Image.fromarray(np.clip(np.asarray(im).astype(int) + np.asarray(lay.filter(ImageFilter.GaussianBlur(26))), 0, 255).astype('u1')); d = ImageDraw.Draw(im)
for _ in range(90):
    x, y, v = random.randrange(W), random.randrange(13, 150), random.randint(120, 235); d.rectangle((x * Z, y * Z, x * Z + 3, y * Z + 3), fill=(v, v, min(255, v + 20)))
def ridge(base, amp, col, low, seed):
    r = random.Random(seed); ph = [r.random() * 6.28 for _ in range(4)]
    top = [base + amp * (math.sin(x / 47 + ph[0]) + .5 * math.sin(x / 19 + ph[1]) + .15 * math.sin(x / 7 + ph[2])) for x in range(W + 1)]
    for y in range(int(min(top)) * Z, H * Z):
        t = min(1, (y / Z - base + amp) / 60); c = tuple(int(a + (b - a) * t) for a, b in zip(col, low))
        for x in range(W):
            if y >= top[x] * Z: d.rectangle((x * Z, y, x * Z + 3, y), fill=c)
    return top
def pine(x, y, h):
    d.rectangle(((x - h * .035) * Z, (y - h * .14) * Z, (x + h * .035) * Z, y * Z), fill=(38, 30, 34))
    for k in range(4):
        w = h * (.30 - .058 * k); t = y - h * (.10 + .2 * k); s = h * .34
        d.polygon([((x - w) * Z, t * Z), ((x + w) * Z, t * Z), (x * Z, (t - s) * Z)], fill=(16, 42 + 5 * k, 48 + 4 * k))
        d.polygon([((x - w * .62) * Z, (t - s * .38) * Z), (x * Z, (t - s) * Z), ((x + w * .30) * Z, (t - s * .62) * Z), ((x - w * .1) * Z, (t - s * .45) * Z)], fill=(196, 212, 236))
ridge(168, 9, (92, 112, 160), (70, 90, 140), 3)
t2 = ridge(188, 6, (140, 160, 204), (104, 126, 178), 8)
for x, h in ((268, 26), (287, 38), (308, 50)): pine(x, t2[x] + 5, h)
ridge(212, 4, (206, 218, 240), (150, 170, 212), 21)
im = dither(im.resize((W, H), Image.LANCZOS))
dark = np.asarray(im).astype(float); dark[176:200] *= .86; dark[200:] *= np.linspace(.5, .28, 40)[:, None, None]; im = Image.fromarray(dark.astype('u1')).convert('RGBA')   # text stands there
# The console with its controller, drawn after photos as well, without the makers' names: dark on the snow, the slot under the cartridge.
def console(on):
    c = Image.new('RGBA', (W * Z, H * Z)); d = ImageDraw.Draw(c); X, Y = 62, 149
    def pt(*p, m=False): return [((X + (196 - x if m else x)) * Z, (Y + y) * Z) for x, y in p]
    def curve(x0, x1, y, dip, n=40): return [(x0 + (x1 - x0) * k / n, y + dip * math.sin(math.pi * k / n)) for k in range(n + 1)]
    def up(y0, y1, a, b, mask):                               # light falls off to the front
        g = Image.new('RGBA', c.size); e = ImageDraw.Draw(g)
        for y in range(int((Y + y0) * Z), int((Y + y1) * Z)):
            t = (y / Z - Y - y0) / (y1 - y0); v = a + (b - a) * t; e.line((0, y, W * Z, y), fill=(int(v), int(v), int(v * 1.06), 255))
        m = Image.new('L', c.size); ImageDraw.Draw(m).polygon(mask, fill=255); c.paste(g, (0, 0), m)
    s = Image.new('RGBA', c.size); e = ImageDraw.Draw(s); e.ellipse((58 * Z, 176 * Z, 264 * Z, 206 * Z), fill=(10, 14, 30, 170)); e.ellipse((0, 184 * Z, 66 * Z, 203 * Z), fill=(10, 14, 30, 170)); c.alpha_composite(s.filter(ImageFilter.GaussianBlur(10)))
    d.polygon(pt((2, 27), (194, 27), (196, 36), (188, 43), *curve(188, 8, 43, 8), (0, 36)), fill=(18, 18, 21))                # the lower shell
    up(3, 48, 92, 46, pt((30, 3), (166, 3), (194, 29), (187, 38), *curve(187, 9, 38, 8), (2, 29)))
    d.line(pt((2, 29), *curve(9, 187, 38, 8), (194, 29)), fill=(122, 123, 130), width=2)
    for m in (False, True):                                   # the ribbed shoulders beside the slot
        d.polygon(pt((29, -2), (45, -2), (43, 13), (12, 20), (13, 15), m=m), fill=(38, 38, 42))
        for k in range(8):
            t = k / 7; a, b = (29 - 15 * t, -1 + 17 * t), (45 - 2 * t, -1 + 13 * t); d.line(pt(a, b, m=m), fill=(128, 129, 136), width=3); d.line(pt((a[0], a[1] + .9), (b[0], b[1] + .9), m=m), fill=(26, 26, 30), width=3)
    d.polygon(pt((50, 3), (146, 3), (149, 14), (47, 14)), fill=(112, 113, 120)); d.polygon(pt((51, 4), (145, 4), (148, 13), (48, 13)), fill=(6, 6, 9)); d.polygon(pt((51, 4), (145, 4), (146, 7), (50, 7)), fill=(34, 34, 40))
    d.ellipse((*pt((52, 16))[0], *pt((144, 35))[0]), fill=(82, 83, 89), outline=(38, 38, 43), width=4); d.arc((*pt((53, 17))[0], *pt((143, 34.6))[0]), 20, 160, fill=(118, 119, 126), width=3)
    d.polygon(pt(*curve(64, 132, 40, -7), *curve(126, 70, 46.5, 1.6)), fill=(28, 28, 32)); d.line(pt(*curve(64, 132, 40, -7)), fill=(104, 105, 112), width=3)                   # the front panel
    if on: d.ellipse((*pt((89, 30.5))[0], *pt((107, 36.5))[0]), fill=(70, 8, 10)); d.ellipse((*pt((90, 30.5))[0], *pt((106, 35.5))[0]), fill=(216, 34, 30)); d.ellipse((*pt((93, 31.2))[0], *pt((101, 33))[0]), fill=(255, 128, 112))
    else: d.ellipse((*pt((89, 30.5))[0], *pt((107, 36.5))[0]), fill=(28, 10, 12)); d.ellipse((*pt((90, 30.5))[0], *pt((106, 35.5))[0]), fill=(74, 18, 18)); d.ellipse((*pt((93, 31.2))[0], *pt((101, 33))[0]), fill=(112, 52, 48))
    for x in (78, 104): d.rounded_rectangle((*pt((x, 46.4))[0], *pt((x + 14, 49.8))[0]), 4, fill=(4, 4, 6), outline=(92, 93, 100), width=2)
    q = [(46, 193), (62, 203), (100, 206), (136, 203), (146, 197)]; r = []                                                    # the cable
    for k in range(61): 
        t = k / 60; w = [(1 - t) ** 4, 4 * t * (1 - t) ** 3, 6 * t * t * (1 - t) ** 2, 4 * t ** 3 * (1 - t), t ** 4]; r.append((sum(a * p[0] for a, p in zip(w, q)) * Z, sum(a * p[1] for a, p in zip(w, q)) * Z))
    d.line(r, fill=(8, 8, 11), width=13, joint='curve'); d.line([(x - 1, y - 3) for x, y in r], fill=(76, 77, 84), width=3, joint='curve'); d.rounded_rectangle((140 * Z, 194 * Z, 153 * Z, 199 * Z), 5, fill=(24, 24, 28), outline=(84, 85, 92), width=2)
    X, Y = 3, 143                                             # the controller, 60 x 54, a little turned
    p = Image.new('RGBA', (60 * 8, 54 * 8)); f = ImageDraw.Draw(p); z = 8
    def rr(a, b, x, y, r, col, **k): f.rounded_rectangle((a * z, b * z, x * z, y * z), int(r * z), fill=col, **k)
    rr(17, 1, 43, 9, 2, (30, 30, 34)); out = [(4, 14), (8, 8), (15, 5), (45, 5), (52, 8), (56, 14), (59, 28), (60, 42), (56, 53), (44, 50), (16, 50), (4, 53), (0, 42), (1, 28)]
    f.polygon([(x * z, y * z) for x, y in out], fill=(24, 24, 28)); f.polygon([((x - 30) * .965 * z + 30 * z, (y - 27) * .955 * z + 26.6 * z) for x, y in out], fill=(84, 85, 91)); f.polygon([((x - 30) * .92 * z + 30 * z, (y - 27) * .91 * z + 27 * z) for x, y in out], fill=(60, 60, 65))
    for k in range(3): f.line(((20 + 2 * k) * z, (8 + 2 * k) * z, (40 - 2 * k) * z, (8 + 2 * k) * z), fill=(100, 101, 108), width=5)
    f.ellipse((7 * z, 9 * z, 20 * z, 22 * z), fill=(34, 34, 38), outline=(104, 105, 112), width=4); rr(12, 10.5, 15, 20.5, .5, (8, 8, 10)); rr(8.5, 14, 18.5, 17, .5, (8, 8, 10))
    for x, y in ((46, 8), (42, 13), (38, 18)): rr(x, y, x + 7, y + 5, 1.5, (90, 12, 10)); rr(x, y - .4, x + 7, y + 4, 1.5, (226, 48, 34)); rr(x + 1.2, y + .2, x + 4.6, y + 1.6, .6, (255, 150, 128))
    rr(25, 16, 27.4, 21, 1, (10, 10, 12)); rr(30, 16, 32.4, 21, 1, (10, 10, 12)); f.line((8 * z, 24.6 * z, 52 * z, 24.6 * z), fill=(20, 20, 23), width=6); rr(15, 26, 45, 50, 1, (50, 50, 55), outline=(24, 24, 27), width=5)
    for k in range(4):
        for x in (18, 27, 36): rr(x, 28.4 + 5.2 * k, x + 6, 31.2 + 5.2 * k, 1.2, (12, 12, 14)); rr(x + .6, 28.6 + 5.2 * k, x + 5.4, 29.6 + 5.2 * k, .5, (112, 113, 120))
    p = p.resize((60 * Z, 54 * Z), Image.LANCZOS).rotate(6, Image.BICUBIC, expand=True); c.alpha_composite(p, (X * Z - 6, Y * Z))
    return c.resize((W, H), Image.LANCZOS)
lit = im.copy(); lit.alpha_composite(console(1)); im.alpha_composite(console(0)); im.alpha_composite(jag.banner('OverDrive', 256, 56, 42), (32, 2))
B.mkdir(exist_ok=True); (B / 'back.bin').write_bytes(raw(im)); (B / 'light.bin').write_bytes(raw(lit.crop((148, 176, 172, 190)))); im.save(B / 'back.png')
# A cartridge as Atari made them (drawn after photos, no picture copied): a round roll along the top, a wide body, the label with round
# upper corners, fine ribs below. Large for the chosen game, small for its neighbours.
CW, CH, SW, SH = 148, 116, 76, 60                             # as it is drawn; BW x BH is shown
BW, BH = 128, 100
ZOOM = [(120, 94), (112, 88), (104, 81), (100, 78), (96, 75)]     # on its way into the slot, as in main.c
LX, LY, LW, LH = 12, 31, 124, 58
def body():
    c = Image.new('RGBA', (CW * Z, CH * Z)); d = ImageDraw.Draw(c)
    def rr(x0, y0, x1, y1, r, f, **k): d.rounded_rectangle((x0 * Z, y0 * Z, x1 * Z - 1, y1 * Z - 1), int(r * Z), fill=f, **k)
    rr(9, 17, 139, 30, 1, (24, 24, 27))                       # the neck under the roll
    rr(3, 24, 145, 116, 2.5, (16, 16, 19)); rr(4, 25, 144, 115, 2, (104, 105, 110)); rr(5, 26, 144, 115, 2, (52, 52, 56)); rr(5, 26, 142, 114, 2, (72, 73, 77))
    for k in range(12):                                       # ribs
        y = 91 + 2 * k; d.rectangle((8 * Z, y * Z, 140 * Z - 1, (y + 1) * Z - 1), fill=(42, 42, 46)); d.rectangle((8 * Z, (y + 1) * Z, 140 * Z - 1, (y + 2) * Z - 1), fill=(86, 87, 92))
    rr(LX - 1, LY - 1, LX + LW + 1, LY + LH + 1, 5, (40, 40, 44)); d.rectangle(((LX - 1) * Z, (LY + 20) * Z, (LX + LW + 1) * Z - 1, (LY + LH + 1) * Z - 1), fill=(40, 40, 44))
    roll = Image.new('RGBA', c.size); e = ImageDraw.Draw(roll); top, h = 0, 23
    for y in range(h * Z):                                    # light from above on a cylinder
        t = y / (h * Z); n = math.sin(math.pi * min(1, t * 1.02)); v = 26 + 66 * n * (1 - t) ** .55 + 58 * math.exp(-((t - .24) / .10) ** 2); e.line((0, y, CW * Z, y), fill=(int(v), int(v), int(v * 1.05), 255))
    m = Image.new('L', c.size); ImageDraw.Draw(m).rounded_rectangle((1 * Z, 1 * Z, 147 * Z - 1, (h - 1) * Z - 1), 8 * Z, fill=255)
    o = Image.new('L', c.size); ImageDraw.Draw(o).rounded_rectangle((0, 0, 148 * Z - 1, h * Z - 1), 9 * Z, fill=255)
    c.paste((14, 14, 17, 255), (0, 0), o); c.paste(roll, (0, 0), m)
    d.arc((139 * Z, 2 * Z, 150 * Z, 21 * Z), 110, 250, fill=(24, 24, 27), width=3); d.arc((-2 * Z, 2 * Z, 9 * Z, 21 * Z), -70, 70, fill=(24, 24, 27), width=3)     # its end caps
    return c.resize((CW, CH), Image.LANCZOS)
def grad(a, b): 
    y = np.linspace(0, 1, LH)[:, None, None]; return Image.fromarray(np.broadcast_to(np.array(a) + (np.array(b) - np.array(a)) * y, (LH, LW, 3)).astype('u1')).convert('RGBA')
def word(text, x, y, l, wide):                                # its left edge, top and width
    w = jag.banner(text, 300, 60, 40); w = w.crop(w.getbbox()); w = w.resize((wide, round(w.height * wide / w.width)), Image.LANCZOS); l.alpha_composite(w, (x, y))
lens = Image.open(P.parent / 'jagmahjongg/art/lens.png').convert('RGBA')
def tile(f, h, turn=0):
    t = lens.crop((0, f * 52, 40, f * 52 + 52)); q = Image.new('RGBA', (46, 58)); ImageDraw.Draw(q).rounded_rectangle((3, 3, 43, 56), 3, fill=(70, 92, 44)); q.alpha_composite(t, (1, 1))
    return q.rotate(turn, Image.BICUBIC, expand=True).resize([round(v * h / 58) for v in q.rotate(turn, expand=True).size], Image.LANCZOS)
def label_jongg():
    l = grad((8, 104, 50), (2, 44, 24))
    for f, x, y, t in ((0, 2, 15, 13), (33, 25, 15, -13), (9, 14, 9, 0)): l.alpha_composite(tile(f, 36, t), (x, y))
    word('JagJongg', 59, 18, l, 62); return l
def label_winds():
    l = grad((10, 18, 66), (132, 66, 88)); d = ImageDraw.Draw(l); d.ellipse((106, 3, 119, 16), fill=(222, 214, 196))
    d.polygon([(0, 46), (18, 38), (40, 45), (66, 34), (92, 43), (124, 36), (124, 58), (0, 58)], fill=(34, 24, 58))
    for f, x, y, t in ((29, 1, 1, 6), (28, 26, 0, -6), (30, 1, 28, -5), (27, 26, 28, 6)): l.alpha_composite(tile(f, 29, t), (x, y))
    word('JagJongg', 56, 9, l, 48); word('Four Winds', 54, 28, l, 68); return l
def label_swarm():
    l = grad((4, 4, 20), (52, 10, 72)); r = random.Random(4)
    for _ in range(60): v = r.randint(110, 255); l.putpixel((r.randrange(LW), r.randrange(LH)), (v, v, 255, 255))
    shot = Image.open(P / 'art/jagswarm.png').convert('RGB')
    def cut(x0, y0, x1, y1, s, at):
        c = shot.crop((x0, y0, x1, y1)); a = np.asarray(c).astype(int); keep = a.max(axis=2) > 100
        c = Image.fromarray(np.dstack([a, keep * 255]).astype('u1')); c = c.resize((round(c.width * s), round(c.height * s)), 0); l.alpha_composite(c, at)
    cut(98, 37, 114, 53, 2, (12, 2)); cut(72, 56, 85, 69, 1, (44, 24)); cut(72, 56, 85, 69, 1, (1, 32)); cut(68, 199, 84, 218, 1, (20, 38))
    word('JagSwarm', 57, 18, l, 65); return l
def cart(l):
    c = body(); m = Image.new('L', (LW * Z, LH * Z)); e = ImageDraw.Draw(m); e.rounded_rectangle((0, 0, LW * Z - 1, LH * Z - 1), 4 * Z, fill=255); e.rectangle((0, 20 * Z, LW * Z, LH * Z), fill=255)
    c.paste(l, (LX, LY), m.resize((LW, LH), Image.LANCZOS)); return c
def solid(c, light=1):
    a = np.asarray(c).copy(); a[..., :3] = (a[..., :3] * light).astype('u1'); a[..., 3] = np.where(a[..., 3] > 127, 255, 0); return Image.fromarray(a)
large = small = zoom = b''; look = Image.open(B / 'back.png').convert('RGBA')
for i, l in enumerate((label_jongg(), label_winds(), label_swarm())): l.convert('RGB').save(B / f'own{i}.png')           # tools/labels.py goes on with them
c = cart(Image.new('RGBA', (LW, LH), (20, 20, 24, 255))); t = c.resize((SW, SH), Image.LANCZOS)
for y in range(48, 58, 2): ImageDraw.Draw(t).line((4, y, 71, y), fill=(40, 40, 44, 255)); ImageDraw.Draw(t).line((4, y + 1, 71, y + 1), fill=(88, 89, 94, 255))
(B / 'cards.bin').write_bytes(raw(solid(c.resize((BW, BH), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 0))), True) + raw(solid(t, .72), True))      # without a label, large and small
(B / 'pointer.bin').write_bytes((P.parent / 'fourwinds/build/pointer.bin').read_bytes())
a = ['; made by tools/mkart.py', '\t.data']
for f in ('back', 'cards', 'light', 'pointer'): a += ['\t.phrase', f'\t.globl _{f}_pix', f'\t.globl {f}_pix', f'_{f}_pix:', f'{f}_pix:', f'\t.incbin "build/{f}.bin"']
(P / 'pictures.s').write_text('\n'.join(a) + '\n')
