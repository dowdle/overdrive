#!/usr/bin/env python3
"""tools/labels.py -> build/labels.bin, card_labels.h: a label for each known game of the card. All of it is drawn here; no box art, no logo and no
screen picture is copied. A game is known by its file name: the letters and digits of a key, in small letters, at the start of the name.
Each label: colours for the large one (256 words), for the small, darker one (256 words), 107 x 50 bytes, 64 x 30 bytes; colour 0 is not drawn."""
import math, random, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
P = Path(__file__).resolve().parent.parent; B = P / 'build'
LW, LH, TW, TH = 107, 50, 64, 30; Z = 8; W, H = LW * Z, LH * Z; pi = math.pi
N = '/usr/share/fonts/google-noto/Noto'; M = '/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-'
FONT = dict(s=N + 'Sans-CondensedBlack.ttf', x=N + 'Sans-ExtraCondensedBlack.ttf', i=N + 'Sans-CondensedBlackItalic.ttf', r=N + 'Serif-CondensedBlack.ttf', ri=N + 'Serif-CondensedBlackItalic.ttf', m=M + 'Black.otf', mi=M + 'BlackItalic.otf')
def mix(a, b, t): return tuple(int(p + (q - p) * t) for p, q in zip(a, b))
class L:
    def __init__(s, a, b, seed=1): s.r = random.Random(seed); s.im = Image.new('RGB', (W, H)); s.d = ImageDraw.Draw(s.im); s.sky(a, b)
    def sky(s, a, b, y0=0, y1=50):
        for y in range(int(y0 * Z), int(y1 * Z)): s.d.line((0, y, W, y), fill=mix(a, b, (y / Z - y0) / (y1 - y0)))
    def p(s, pts, c, line=None, w=1):
        q = [(x * Z, y * Z) for x, y in pts]; s.d.polygon(q, fill=c)
        if line: s.d.line(q + [q[0]], fill=line, width=int(w * Z), joint='curve')
    def l(s, pts, c, w=1): s.d.line([(x * Z, y * Z) for x, y in pts], fill=c, width=max(1, int(w * Z)), joint='curve')
    def o(s, x, y, rx, c, ry=None, line=None, w=1): ry = ry or rx; s.d.ellipse(((x - rx) * Z, (y - ry) * Z, (x + rx) * Z, (y + ry) * Z), fill=c, outline=line, width=int(w * Z))
    def b(s, x0, y0, x1, y1, c, r=0): s.d.rounded_rectangle((x0 * Z, y0 * Z, x1 * Z, y1 * Z), r * Z, fill=c)
    def a(s, x, y, r, a0, a1, c, w=1, ry=None): ry = ry or r; s.d.arc(((x - r) * Z, (y - ry) * Z, (x + r) * Z, (y + ry) * Z), a0, a1, fill=c, width=int(w * Z))
    def glow(s, x, y, r, c, ry=None):
        g = Image.new('RGB', (W, H)); ry = ry or r; ImageDraw.Draw(g).ellipse(((x - r) * Z, (y - ry) * Z, (x + r) * Z, (y + ry) * Z), fill=c)
        g = np.asarray(g.resize((W // 4, H // 4)).filter(ImageFilter.GaussianBlur(min(r, ry) * Z / 9)).resize((W, H), Image.BILINEAR)).astype(int); s.im = Image.fromarray(np.clip(np.asarray(s.im).astype(int) + g, 0, 255).astype('u1')); s.d = ImageDraw.Draw(s.im)
    def ball(s, x, y, r, c, dark=None):
        dark = dark or mix(c, (0, 0, 0), .75)
        for k in range(24): t = k / 23; s.o(x - r * .3 * t, y - r * .3 * t, r * (1 - t * .92), mix(dark, mix(c, (255, 255, 255), max(0, t - .7) * 1.6), t ** .7))
    def stars(s, n=50, y1=50):
        for _ in range(n): x, y, v = s.r.uniform(0, 107), s.r.uniform(0, y1), s.r.randint(110, 255); s.o(x, y, s.r.choice((.3, .4, .6)), (v, v, 255))
    def burst(s, x, y, r, c, c2=(255, 250, 200), n=11):
        s.glow(x, y, r * 1.1, mix((0, 0, 0), c, .6))
        for q, col in ((1, c), (.66, mix(c, c2, .6)), (.36, c2)): s.p([(x + math.cos(k * pi / n) * r * q * (1 if k % 2 else .5) * s.r.uniform(.85, 1.1), y + math.sin(k * pi / n) * r * q * (1 if k % 2 else .5)) for k in range(2 * n)], col)
    def hills(s, y, amp, c, f=17, ph=0): s.p([(0, 50)] + [(x, y + amp * (math.sin(x / f + ph) + .5 * math.sin(x / f * 2.3 + ph * 2))) for x in range(0, 109, 2)] + [(107, 50)], c)
    def peaks(s, y, h, c, n=7, snow=None):
        for k in range(n):
            x = (k + s.r.uniform(.2, .8)) * 107 / n; t = h * s.r.uniform(.6, 1); q = t * .95; s.p([(x - q, y), (x, y - t), (x + q, y)], c)
            if snow: s.p([(x - q * .3, y - t * .7), (x, y - t), (x + q * .3, y - t * .7), (x + q * .1, y - t * .62), (x - q * .08, y - t * .74)], snow)
    def city(s, y, c, win=None, lo=6, hi=22):
        x = -1
        while x < 108:
            w = s.r.uniform(5, 10); h = s.r.uniform(lo, hi); s.b(x, y - h, x + w - .6, y, c)
            if win:
                for a in range(int(w // 2.2)):
                    for b in range(int(h // 3)):
                        if s.r.random() < .5: s.b(x + 1 + a * 2.2, y - h + 1.4 + b * 3, x + 2.1 + a * 2.2, y - h + 2.8 + b * 3, win)
            x += w
    def grid(s, y, c, vx=53, n=16, w=.5):
        for k in range(-n, n + 1): s.l([(vx + k * 3, y), (vx + k * 17, 50)], c, w)
        for k in range(8): s.l([(0, y + (50 - y) * (k / 7) ** 2), (107, y + (50 - y) * (k / 7) ** 2)], c, w)
    def shape(s, x, y, k, pts, c, line=None, w=.6, turn=0): ca, sa = math.cos(turn), math.sin(turn); q = [(x + k * (a * ca - b * sa), y + k * (a * sa + b * ca)) for a, b in pts]; s.p(q, c, line, w); return q
    def word(s, lines, x, y, w, h, f='s', c=(255, 240, 200), c2=None, edge=(0, 0, 0), e=1.0, turn=0, space=.02):
        lines = lines.split('|'); hh = h / len(lines); lay = Image.new('L', (W, H)); d = ImageDraw.Draw(lay)
        for i, t in enumerate(lines):
            font = ImageFont.truetype(FONT[f], 200); bx = font.getbbox(t); tm = Image.new('L', (bx[2] - bx[0] + 8, bx[3] - bx[1] + 8)); ImageDraw.Draw(tm).text((4 - bx[0], 4 - bx[1]), t, font=font, fill=255)
            k = min(w * Z / tm.width, hh * (1 - space) * Z / tm.height * 1.0); sx = min(w * Z / tm.width, k * 1.3); tm = tm.resize((max(1, int(tm.width * sx)), max(1, int(tm.height * k))), Image.LANCZOS); lay.paste(tm, (int((x + w / 2) * Z - tm.width / 2), int((y + hh * (i + .5)) * Z - tm.height / 2)), tm)
        if turn: lay = lay.rotate(turn, Image.BICUBIC, center=((x + w / 2) * Z, (y + h / 2) * Z))
        r = int(e * Z); out = lay.filter(ImageFilter.MaxFilter(r * 2 + 1)); s.im.paste(edge, (0, 0), out); g = Image.new('RGB', (W, H)); q = ImageDraw.Draw(g)
        for yy in range(H): q.line((0, yy, W, yy), fill=mix(c, c2 or c, min(1, max(0, (yy / Z - y) / h))))
        s.im.paste(g, (0, 0), lay); s.d = ImageDraw.Draw(s.im)
WHITE, BLACK, RED, GOLD, STEEL = (250, 250, 250), (8, 8, 12), (222, 40, 30), (255, 204, 60), (150, 158, 172)
SHIP = [(1, 0), (.1, -.22), (-.5, -.62), (-.75, -.6), (-.5, -.2), (-.85, 0), (-.5, .2), (-.75, .6), (-.5, .62), (.1, .22)]
CAR = [(-1, .1), (-.92, -.12), (-.5, -.2), (-.25, -.48), (.3, -.48), (.6, -.18), (.95, -.08), (1, .14), (1, .2), (-1, .2)]
TANK = [(-1, .3), (-.8, 0), (-.4, -.05), (-.3, -.35), (.25, -.35), (.35, -.22), (1.05, -.3), (1.05, -.2), (.4, -.05), (.8, 0), (1, .3), (.8, .55), (-.8, .55)]
def car(s, x, y, k, c): s.shape(x, y, k, CAR, c, BLACK); s.p([(x - .2 * k, y - .42 * k), (x + .26 * k, y - .42 * k), (x + .48 * k, y - .2 * k), (x - .4 * k, y - .2 * k)], (150, 210, 240)); [(s.o(x + q * k, y + .2 * k, .22 * k, BLACK), s.o(x + q * k, y + .2 * k, .1 * k, STEEL)) for q in (-.6, .6)]
def hover(s, x, y, k, c): s.shape(x, y, k, TANK, c, BLACK); s.o(x, y + .55 * k, k * .8, (90, 200, 255), .12 * k)
def soccer(s, x, y, r):
    s.ball(x, y, r, (245, 245, 245), (110, 110, 120)); q = lambda R, a: (x + R * r * math.cos(a), y + R * r * math.sin(a)); s.p([q(.36, k * 2 * pi / 5 - pi / 2) for k in range(5)], (20, 20, 26))
    for k in range(5): a = k * 2 * pi / 5 - pi / 2; s.l([q(.36, a), q(.72, a)], (40, 40, 46), r * .07); s.p([q(.72, a), q(.92, a - .3), q(1, a - .12), q(1, a + .12), q(.92, a + .3)], (20, 20, 26))
def hoopball(s, x, y, r):
    s.ball(x, y, r, (236, 122, 36), (120, 46, 10)); c = (50, 20, 8); s.l([(x - r, y), (x + r, y)], c, r * .08); s.l([(x, y - r), (x, y + r)], c, r * .08); s.a(x - r * 1.25, y, r, -52, 52, c, r * .08); s.a(x + r * 1.25, y, r, 128, 232, c, r * .08)
def hoop(s, x, y, k): 
    s.b(x - k, y - 1.3 * k, x + k, y, (236, 238, 242), 1); s.b(x - .4 * k, y - .75 * k, x + .4 * k, y - .15 * k, RED); s.b(x - .3 * k, y - .65 * k, x + .3 * k, y - .15 * k, (236, 238, 242))
    for j in range(6): s.l([(x - .55 * k + j * .22 * k, y + .1 * k), (x - .3 * k + j * .12 * k, y + k)], WHITE, .5); s.l([(x - .3 * k + j * .12 * k, y + k), (x - .33 * k + j * .22 * k, y + .1 * k)], WHITE, .5)
    s.a(x, y + .1 * k, .6 * k, 0, 360, (240, 90, 20), 1.2, .16 * k)
def football(s, x, y, r, turn=-.5):
    pts = [(math.cos(t * pi / 20) * r, math.sin(t * pi / 20) * r * .58 * (1 - .25 * abs(math.cos(t * pi / 20)) ** 3)) for t in range(40)]; f = lambda a, b: (x + a * math.cos(turn) - b * math.sin(turn), y + a * math.sin(turn) + b * math.cos(turn))
    s.p([f(*q) for q in pts], (140, 68, 28), (50, 20, 8), .8); s.p([f(a * .85, b * .6 - r * .1) for a, b in pts], (176, 92, 42)); s.l([f(-.36 * r, 0), f(.36 * r, 0)], WHITE, r * .08); [s.l([f(k * r * .12, -.14 * r), f(k * r * .12, .14 * r)], WHITE, r * .07) for k in range(-2, 3)]
def mech(s, x, y, k, c):
    d = mix(c, BLACK, .5); h = mix(c, WHITE, .4)
    for m in (-1, 1): s.p([(x + m * .15 * k, y + .2 * k), (x + m * .5 * k, y + .25 * k), (x + m * .55 * k, y + 1.1 * k), (x + m * .75 * k, y + 1.3 * k), (x + m * .15 * k, y + 1.3 * k)], c, BLACK, .5); s.b(*sorted((x + m * .55 * k, x + m * .95 * k)), 0, 0, c) if 0 else None; s.p([(x + m * .5 * k, y - .75 * k), (x + m * 1.05 * k, y - .7 * k), (x + m * 1.05 * k, y - .25 * k), (x + m * .95 * k, y + .45 * k), (x + m * .7 * k, y + .45 * k), (x + m * .7 * k, y - .3 * k), (x + m * .5 * k, y - .35 * k)], d, BLACK, .5)
    s.p([(x - .5 * k, y - .75 * k), (x + .5 * k, y - .75 * k), (x + .38 * k, y + .3 * k), (x - .38 * k, y + .3 * k)], c, BLACK, .5); s.p([(x - .4 * k, y - .68 * k), (x + .1 * k, y - .68 * k), (x - .1 * k, y - .1 * k), (x - .34 * k, y - .1 * k)], h); s.b(x - .22 * k, y - 1.15 * k, x + .22 * k, y - .72 * k, d, .6); s.b(x - .17 * k, y - 1 * k, x + .17 * k, y - .86 * k, (255, 220, 60))
def bike(s, x, y, k, c, turn=0):
    ca, sa = math.cos(turn), math.sin(turn); f = lambda a, b: (x + k * (a * ca - b * sa), y + k * (a * sa + b * ca))
    for q in (-.62, .62): u = f(q, .3); s.o(*u, .3 * k, BLACK); s.o(*u, .19 * k, STEEL); s.o(*u, .1 * k, BLACK)
    s.p([f(*q) for q in ((-.85, -.12), (-.3, -.08), (.05, -.25), (.42, -.3), (.62, .28), (.4, .2), (.1, .34), (-.3, .3), (-.5, .08))], c, BLACK, .4); s.p([f(*q) for q in ((-.42, -.1), (-.3, -.55), (.1, -.72), (.3, -.5), (.44, -.26), (.2, -.3), (0, -.45), (-.1, -.08))], (40, 44, 60), BLACK, .4); s.o(*f(.22, -.72), .17 * k, c, line=BLACK, w=.4)
def dino(s, x, y, k, c): s.shape(x, y, k, [(-1.1, .1), (-.5, .15), (-.2, -.2), (.1, -.35), (.2, -.85), (.45, -1), (.85, -.9), (.95, -.7), (.5, -.62), (.45, -.3), (.7, -.2), (.68, -.1), (.4, -.12), (.35, .25), (.4, .8), (.55, .9), (.15, .9), (.1, .4), (-.1, .45), (-.05, .9), (.05, .95), (-.35, .95), (-.35, .4), (-.6, .3)], c, BLACK); s.o(x + .5 * k, y - .84 * k, .07 * k, BLACK)
def web(s, x, y, c1, c2, n=16, r=30):
    inn = [(x + 4 * math.cos(k * 2 * pi / n), y + 3 * math.sin(k * 2 * pi / n)) for k in range(n)]; out = [(x - 3 + (r if k % 2 else r * .84) * math.cos(k * 2 * pi / n), y + r * .74 * (1 if k % 2 else .86) * math.sin(k * 2 * pi / n)) for k in range(n)]
    for k in range(n):
        j = (k + 1) % n; s.p([inn[k], out[k], out[j], inn[j]], mix((4, 4, 20), c2, .25 + .2 * (k % 2)), c1, .5)
        for t in (.3, .62): s.l([(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for a, b in ((inn[k], out[k]), (inn[j], out[j]))], mix(c1, c2, t), .4)
def helmet(s, x, y, k, c): s.p([(x - k * 1.1, y)] + [(x - k * math.cos(t * pi / 16), y - .9 * k * math.sin(t * pi / 16)) for t in range(17)] + [(x + 1.1 * k, y), (x + 1.1 * k, y + .16 * k), (x - 1.1 * k, y + .16 * k)], c, BLACK, .7); s.a(x - .1 * k, y - .05 * k, .72 * k, 200, 270, mix(c, WHITE, .4), .12 * k)
def goalposts(s, x, y, k): s.l([(x, y), (x, y - .5 * k)], GOLD, 1.4); s.l([(x - .5 * k, y - 1.4 * k), (x - .5 * k, y - .5 * k), (x + .5 * k, y - .5 * k), (x + .5 * k, y - 1.4 * k)], GOLD, 1.2)
def pitch(s, y=24, a=(38, 132, 50), b=(28, 108, 42)):
    s.b(0, y, 107, 50, a)
    for k in range(0, 9, 2): s.p([(53 + (k * 15 - 60) * .55, y), (53 + (k * 15 - 45) * .55, y), (53 + (k * 15 - 45) * 1.6, 50), (53 + (k * 15 - 60) * 1.6, 50)], b)

T = []                                                    # name, keys, function
def game(name, *keys):
    def deco(f): T.append((name, keys, f)); return f
    return deco
@game('Aircars', 'aircars')
def _(): s = L((250, 150, 60), (120, 40, 60)); s.city(34, (70, 24, 50), hi=16); s.b(0, 34, 107, 50, (50, 22, 40)); s.grid(34, (200, 80, 60)); car(s, 30, 34, 20, (40, 120, 220)); s.o(30, 43, 18, (120, 230, 255), 1.6); s.word('AIR|CARS', 58, 6, 44, 34, 'i', WHITE, GOLD); return s
@game('Alien vs Predator', 'alienvspredator', 'aliensvspredator', 'alienvs', 'avp')
def _():
    s = L((6, 14, 10), (2, 4, 4)); s.glow(26, 24, 20, (10, 90, 46)); c = (14, 30, 24)
    for k in range(5): s.l([(6 + k * 4.5, 42 + k), (9 + k * 5, 33)], (22, 60, 44), 2.4)
    for k in range(16): t = k / 15; s.o(12 + 22 * t, 17 + 5 * t * t, 9.5 - 1.5 * t, mix(c, (20, 48, 36), t), 8.5 - 1.5 * t)      # the long skull, the jaw, its shine
    s.p([(33, 18), (43, 24), (44, 30), (37, 33), (28, 30)], (26, 58, 44)); s.p([(29, 34), (42, 33), (40, 38), (31, 38)], (26, 58, 44)); s.l([(6, 13), (14, 9.5), (26, 11), (36, 17)], (130, 230, 170), 1.3); s.l([(9, 17), (18, 14), (28, 16)], (50, 120, 84), .8)
    for k in range(5): s.p([(33 + k * 2.2, 30.5), (34.8 + k * 2.2, 30.5), (33.9 + k * 2.2, 33.8)], WHITE); s.p([(33 + k * 1.8, 35.6), (34.6 + k * 1.8, 35.6), (33.8 + k * 1.8, 33)], WHITE)
    for a in range(3): s.o(22 + 3 * math.cos(a * 2.09 - pi / 2), 19 + 3 * math.sin(a * 2.09 - pi / 2), 1.3, (255, 40, 30))
    s.word('ALIEN', 52, 5, 51, 13, 'x', (190, 240, 200), (60, 160, 90)); s.word('VS', 70, 20, 14, 8, 'ri', WHITE); s.word('PREDATOR', 50, 30, 54, 14, 'x', (255, 110, 70), (180, 20, 16)); return s
@game("Arena Football '95", 'arenafootball')
def _(): s = L((20, 30, 90), (70, 30, 110)); pitch(s, 32); [s.glow(x, 2, 7, (120, 120, 90)) for x in (12, 53, 94)]; goalposts(s, 86, 40, 24); football(s, 28, 21, 16); s.word("ARENA|FOOTBALL '95", 6, 28, 95, 20, 'i', WHITE, GOLD); return s
@game('Atari Karts', 'atarikarts')
def _(): s = L((90, 190, 255), (200, 240, 255)); s.hills(26, 3, (70, 170, 70)); s.p([(30, 26), (60, 26), (107, 50), (0, 50)], (90, 90, 100)); [s.p([(44 + (k % 2) * 0 - .5 - t, 28 + t * 5), (46 + t, 28 + t * 5), (47 + t, 31 + t * 5), (43 - t, 31 + t * 5)], WHITE) for k, t in enumerate(range(4))]; car(s, 28, 34, 15, RED); s.o(29, 25, 5, GOLD, line=BLACK, w=.5); s.b(26, 23, 35, 26, BLACK, 1); s.word('ATARI|KARTS', 55, 7, 48, 34, 'mi', GOLD, (255, 120, 20), (120, 10, 40)); return s
@game('Attack of the Mutant Penguins', 'attackofthemutantpenguins', 'attackofthemutant', 'mutantpenguins')
def _():
    s = L((90, 30, 130), (230, 110, 160)); s.hills(40, 2, (240, 246, 255))
    for x, k in ((20, 1), (42, .72)): s.o(x, 28, 11 * k, (24, 24, 40), 15 * k); s.o(x, 31, 7.5 * k, WHITE, 11 * k); [(s.o(x + m * 3.6 * k, 19, 3.2 * k, (190, 255, 80)), s.o(x + m * 3.6 * k, 19.5, 1.3 * k, RED)) for m in (-1, 1)]; s.p([(x - 4 * k, 23), (x + 4 * k, 23), (x, 28)], (255, 150, 20)); [s.o(x + m * 5 * k, 28 + 15 * k, 4 * k, (255, 150, 20), 1.6 * k) for m in (-1, 1)]
    s.word('ATTACK OF THE', 54, 5, 48, 7, 's', WHITE); s.word('MUTANT|PENGUINS', 54, 14, 48, 26, 'x', (200, 255, 90), (60, 190, 60)); return s
@game('Barkley Shut Up and Jam!', 'barkley')
def _(): s = L((40, 20, 90), (230, 90, 40)); s.city(40, (28, 14, 50), (240, 190, 80)); s.b(0, 40, 107, 50, (80, 76, 84)); hoop(s, 86, 20, 13); hoopball(s, 66, 12, 7); s.word('BARKLEY', 4, 12, 56, 15, 'i', WHITE, GOLD); s.word('SHUT UP AND JAM!', 4, 32, 72, 11, 'i', (255, 230, 90), (255, 120, 30)); return s
def sphere(gold): s = L((2, 2, 14), (14, 6, 40), 3); s.stars(70); c = (230, 180, 60) if gold else (70, 120, 230); s.a(27, 25, 22, 0, 360, mix(c, WHITE, .3), .8, 7); s.ball(27, 25, 14, c); [s.a(27, 25, 14, 0, 360, mix(c, WHITE, .4), .4, q) for q in (4, 9)]; s.a(27, 25, 22, 10, 170, mix(c, WHITE, .5), 1, 7); s.shape(88, 12, 9, SHIP, STEEL, BLACK, .5, 2.7); s.l([(79, 16), (42, 32)], (120, 255, 120), .9); s.word('BATTLE|SPHERE' + ('|GOLD' if gold else ''), 48, 19 if gold else 21, 55, 28 if gold else 24, 'mi', WHITE, c); return s
game('BattleSphere Gold', 'battlespheregold')(lambda: sphere(1)); game('BattleSphere', 'battlesphere')(lambda: sphere(0))
@game('Breakout 2000', 'breakout2000', 'breakout')
def _():
    s = L((10, 10, 40), (40, 10, 70)); cs = (RED, (240, 130, 30), (240, 220, 50), (50, 190, 80), (60, 120, 240))
    for r in range(5):
        for k in range(9):
            x, y = k * 12 + (r % 2) * 1, 2 + r * 4.4
            if (r, k) not in ((4, 3), (4, 4), (3, 4)): s.b(x, y, x + 11, y + 3.6, mix(cs[r], BLACK, .4)); s.b(x, y, x + 10.4, y + 2.8, cs[r])
    s.ball(47, 22, 3.4, WHITE); s.l([(47, 26), (62, 45)], (150, 150, 220), .8); s.b(56, 45.5, 76, 48, (120, 220, 255), 1.2); s.word('BREAKOUT|2000', 5, 26, 97, 18, 'm', WHITE, (120, 220, 255)); return s
@game('Brett Hull Hockey', 'bretthullhockey', 'bretthull')
def _(): s = L((210, 232, 250), (250, 252, 255)); s.b(0, 0, 107, 12, (30, 50, 110)); s.b(0, 12, 107, 14, GOLD); s.a(26, 46, 20, 0, 360, RED, 1, 9); s.l([(107, 2), (62, 40), (46, 42)], (150, 96, 44), 3); s.l([(60, 41), (46, 42.5)], BLACK, 4); s.o(33, 41, 8, BLACK, 3.4); s.b(25, 38, 41, 41, BLACK); s.o(33, 38, 8, (60, 60, 70), 3.2); s.word('BRETT HULL', 4, 1, 62, 9, 'i', WHITE); s.word('HOCKEY', 4, 16, 66, 17, 'i', RED, (130, 10, 20), WHITE); return s
@game('Brutal Sports Football', 'brutalsportsfootball', 'brutalsports')
def _(): s = L((70, 10, 10), (20, 4, 4)); s.hills(42, 2, (36, 60, 24)); football(s, 25, 23, 17); [s.p([(25 + 18 * math.cos(a), 23 + 11 * math.sin(a)), (25 + 24 * math.cos(a + .1), 23 + 17 * math.sin(a + .1)), (25 + 17 * math.cos(a + .3), 23 + 10 * math.sin(a + .3))], STEEL, BLACK, .4) for a in (.4, 1.4, 2.4, 3.4, 4.4, 5.4)]; s.word('BRUTAL', 50, 5, 53, 17, 'x', (255, 90, 50), (170, 10, 10)); s.word('SPORTS|FOOTBALL', 52, 25, 49, 20, 'x', WHITE, STEEL); return s
@game('Bubsy in Fractured Furry Tales', 'bubsy')
def _():
    s = L((90, 200, 250), (250, 230, 150)); s.hills(38, 3, (80, 180, 70)); s.p([(3, 12), (24, 16), (45, 12), (45, 40), (24, 44), (3, 40)], (120, 60, 30)); s.p([(5, 10), (24, 14), (24, 41), (5, 37)], (252, 244, 220)); s.p([(43, 10), (24, 14), (24, 41), (43, 37)], (236, 224, 196))
    s.o(24, 28, 7, (230, 120, 30), 6); [s.o(24 + x, 28 + y, 2.7, (230, 120, 30), 3.3) for x, y in ((-8, -6), (-3, -10), (3, -10), (8, -6))]; s.word('BUBSY', 48, 4, 56, 21, 'm', (255, 170, 40), RED, WHITE); s.word('FRACTURED|FURRY TALES', 50, 28, 52, 17, 's', WHITE, (255, 240, 120), (40, 40, 110)); return s
@game('Cannon Fodder', 'cannonfodder')
def _():
    s = L((120, 160, 90), (60, 90, 40)); s.hills(36, 3, (50, 74, 30)); helmet(s, 26, 25, 17, (86, 100, 52)); s.l([(47, 48), (45, 34)], (30, 90, 30), 1); [s.o(45 + 3.4 * math.cos(a), 32 + 3 * math.sin(a), 3.6, RED) for a in (0, 1.57, 3.14, 4.71)]; s.o(45, 32, 1.7, BLACK)
    s.word('CANNON|FODDER', 54, 9, 48, 32, 'x', (250, 236, 170), (220, 160, 50), (40, 40, 10)); return s
@game('Checkered Flag', 'checkeredflag')
def _():
    s = L((40, 90, 200), (150, 200, 250)); q = lambda u, v: (4 + u * 6.4, 4 + v * 6 + 2.6 * math.sin(u * .8) + 1.2 * u)
    for u in range(8):
        for v in range(5): s.p([q(u, v), q(u + 1, v), q(u + 1, v + 1), q(u, v + 1)], BLACK if (u + v) % 2 else WHITE)
    s.b(0, 41, 107, 50, (70, 70, 78)); s.l([(4, 3), (4, 50)], (200, 170, 90), 1.6); s.word('CHECKERED|FLAG', 34, 13, 70, 30, 'i', RED, (150, 0, 20), WHITE, 1.2); return s
@game('Club Drive', 'clubdrive')
def _(): s = L((255, 110, 150), (255, 210, 110)); s.o(80, 20, 12, (255, 250, 200)); s.hills(29, 2, (120, 60, 130)); s.p([(68, 29), (76, 29), (90, 50), (0, 50)], (70, 66, 84)); [s.p([(71 - t * 7, 31 + t * 5), (72.5 - t * 7, 31 + t * 5), (68 - t * 8, 34 + t * 5), (65 - t * 8, 34 + t * 5)], GOLD) for t in range(4)]; car(s, 33, 35, 20, (250, 220, 30)); s.word('CLUB DRIVE', 5, 4, 72, 17, 'mi', WHITE, (120, 240, 255), (90, 20, 100)); return s
@game('Cybermorph', 'cybermorph')
def _(): s = L((4, 6, 30), (20, 50, 70), 5); s.stars(40, 30); s.ball(88, 12, 9, (90, 200, 120)); s.peaks(44, 13, (20, 90, 60), 6); s.peaks(50, 9, (40, 150, 80), 8); q = s.shape(33, 19, 21, SHIP, (150, 170, 190), BLACK, .6, -.25); s.shape(35, 18.4, 9, SHIP, (240, 90, 40), None, 1, -.25); s.word('CYBERMORPH', 5, 30, 97, 15, 'm', (170, 255, 200), (30, 150, 110)); return s
@game('Defender 2000', 'defender2000', 'defender')
def _():
    s = L((6, 0, 30), (60, 0, 80), 7); s.stars(40); s.l([(x * 5.4, 44 - 7 * abs(math.sin(x * 1.9))) for x in range(21)], (255, 120, 30), 1); s.shape(24, 16, 14, [(-1, -.1), (-.8, -.45), (-.45, -.1), (.3, -.12), (1, .12), (.2, .25), (-.7, .25)], (200, 210, 230), BLACK, .5)
    for k, c in enumerate(((255, 80, 80), (255, 230, 80), (90, 255, 120), (90, 180, 255))): s.l([(39 + k * 14, 17.7), (53 + k * 14, 17.7)], c, 1.4)
    for x, y in ((82, 9), (95, 25), (70, 26)): s.o(x, y, 3.4, (70, 230, 90), 2.6); s.o(x, y, 1.2, BLACK); s.l([(x - 2, y + 2), (x - 3.5, y + 5)], (70, 230, 90), .7); s.l([(x + 2, y + 2), (x + 3.5, y + 5)], (70, 230, 90), .7)
    s.word('DEFENDER', 4, 24, 62, 13, 'mi', WHITE, (255, 160, 40)); s.word('2000', 66, 32, 37, 14, 'mi', (120, 240, 255), (40, 90, 255)); return s
@game('Doom', 'doom')
def _():
    s = L((60, 6, 0), (230, 90, 10), 9); [s.glow(s.r.uniform(0, 107), 46, 9, (150, 50, 0)) for _ in range(7)]; s.peaks(50, 20, (34, 6, 6), 9)
    s.shape(53, 22, 1, [(-15, -9), (-24, -21), (-21, -4), (-14, 4), (-10, 13), (0, 18), (10, 13), (14, 4), (21, -4), (24, -21), (15, -9), (0, -13)], (30, 4, 4), (150, 30, 10), .8); [s.p([(53 + m * 3, 20), (53 + m * 12, 14), (53 + m * 10, 21)], (255, 240, 80)) for m in (-1, 1)]
    s.word('DOOM', 8, 21, 91, 25, 'x', (220, 226, 240), (150, 60, 20), (20, 4, 4), 1.4); return s
@game('Double Dragon V', 'doubledragon')
def _():
    s = L((20, 20, 70), (120, 20, 30))
    for m, c in ((1, (230, 60, 30)), (-1, (40, 130, 240))):
        pts = [(28 + m * (17 * math.cos(t / 6) * (1 - t / 34)), 25 + m * (18 * math.sin(t / 6) * (1 - t / 34))) for t in range(22)]
        for k, q in enumerate(pts): s.o(*q, 1.4 + 3 * math.sin(pi * min(1, (k + 3) / 25)), c)
        x, y = pts[0]; s.p([(x - 4 * m, y), (x + 4 * m, y - 1 * m), (x + 2 * m, y - 9 * m), (x - 3 * m, y - 6 * m)], c); s.o(x, y - 3 * m, 1.2, GOLD)
    s.word('DOUBLE|DRAGON', 52, 4, 51, 27, 'ri', GOLD, (255, 90, 20)); s.word('THE SHADOW FALLS', 54, 34, 34, 7, 's', WHITE); s.word('V', 90, 30, 13, 17, 'r', (120, 200, 255), (40, 70, 220)); return s
@game('Dragon: The Bruce Lee Story', 'dragonthebruceleestory', 'dragonthebrucelee', 'dragon', 'brucelee')
def _(): s = L((250, 190, 50), (200, 50, 20)); s.o(27, 25, 20, (250, 226, 140)); s.l([(12, 12), (24, 30)], (60, 24, 10), 4.4); s.l([(42, 12), (31, 30)], (60, 24, 10), 4.4); [s.o(12 + 1.5 * k + 0, 11 - 4 * math.sin(k / 20 * pi) - 0, .9, STEEL) if 0 else s.o(12 + 1.5 * k, 11 - 5 * math.sin(k / 20 * pi), .9, (90, 90, 100)) for k in range(21)]; s.word('DRAGON', 48, 7, 55, 18, 'r', (150, 10, 10), (70, 0, 0), GOLD); s.word('THE BRUCE LEE|STORY', 52, 28, 49, 16, 's', WHITE, None, (90, 10, 10)); return s
@game('Evolution: Dino Dudes', 'evolutiondinodudes', 'evolution', 'dinodudes')
def _(): s = L((250, 180, 90), (255, 230, 150)); s.p([(74, 40), (86, 12), (94, 12), (107, 40)], (150, 80, 50)); s.p([(85, 14), (90, 8), (95, 14), (92, 20), (88, 17)], RED); s.hills(40, 1.5, (120, 160, 60)); dino(s, 25, 24, 17, (90, 180, 70)); s.word('EVOLUTION', 47, 6, 40, 8, 's', (110, 40, 20), None, (255, 240, 190)); s.word('DINO|DUDES', 46, 16, 57, 27, 'm', (255, 240, 120), (240, 120, 30), (90, 30, 10), 1.3); return s
@game('Fever Pitch Soccer', 'feverpitch')
def _(): s = L((250, 130, 30), (255, 220, 90)); pitch(s, 32); s.burst(25, 24, 21, (255, 90, 10)); soccer(s, 25, 24, 13); s.word('FEVER|PITCH', 47, 4, 56, 28, 'i', WHITE, (255, 240, 80), (150, 10, 20), 1.2); s.word('SOCCER', 60, 35, 36, 11, 'i', WHITE, None, (10, 60, 20)); return s
@game('Fight for Life', 'fightforlife')
def _(): s = L((30, 10, 60), (170, 30, 60)); s.b(0, 40, 107, 50, (60, 40, 90)); s.burst(27, 22, 22, (255, 170, 30)); s.b(15, 14, 38, 31, (226, 160, 116), 5); [s.b(15 + k * 5.8, 11, 20.2 + k * 5.8, 23, (240, 180, 136), 2.4) for k in range(4)]; s.b(14, 24, 31, 30, (214, 146, 104), 2.6); s.b(17, 31, 36, 38, RED, 1); s.word('FIGHT|FOR|LIFE', 55, 4, 47, 41, 'x', WHITE, (255, 170, 60)); return s
@game('Flashback', 'flashback')
def _(): s = L((10, 40, 50), (20, 110, 90)); [s.p([(x, 50), (x + 3, 50), (x + 5, 0), (x - 1, 0)], (8, 40, 34)) for x in (4, 46, 82, 99)]; [s.o(x, 0, 14, (12, 70, 46), 8) for x in (4, 30, 60, 90)]; s.b(0, 44, 107, 50, (10, 50, 40)); s.p([(21, 27), (28, 23), (35, 27), (28, 31)], (150, 240, 255)); s.p([(21, 27), (28, 31), (28, 40), (21, 36)], (40, 130, 200)); s.p([(35, 27), (28, 31), (28, 40), (35, 36)], (80, 180, 230)); s.glow(28, 31, 13, (30, 110, 120)); s.word('FLASHBACK', 6, 6, 95, 17, 'mi', WHITE, (110, 220, 240), (0, 30, 40)); s.word('THE QUEST FOR IDENTITY', 42, 32, 60, 7, 's', (230, 250, 190)); return s
@game('Flip Out!', 'flipout')
def _():
    s = L((250, 210, 90), (250, 150, 70)); cs = (RED, (60, 190, 90), (60, 130, 240), (250, 230, 60), (200, 80, 220))
    for k, (x, y, t) in enumerate(((10, 14, .2), (27, 9, -.4), (43, 17, .5), (14, 35, -.3), (33, 34, .3))): s.shape(x, y, 7.6, [(-.8, -1), (.8, -1), (.8, 1), (-.8, 1)], cs[k], WHITE, 1, t); s.o(x - 1.6, y - 1, 1, BLACK); s.o(x + 1.6, y - 1, 1, BLACK); s.a(x, y + .6, 2.6, 20, 160, BLACK, .7)
    s.word('FLIP|OUT!', 53, 7, 50, 36, 'm', WHITE, (255, 250, 150), (190, 30, 60), 1.4, 6); return s
@game('Frog Feast', 'frogfeast')
def _(): s = L((110, 210, 240), (190, 240, 220)); s.b(0, 36, 107, 50, (40, 120, 190)); s.o(27, 40, 24, (40, 150, 60), 5); s.o(27, 31, 14, (70, 200, 60), 9); [(s.o(27 + m * 7, 20, 5, (70, 200, 60)), s.o(27 + m * 7, 20, 3.4, WHITE), s.o(27 + m * 7 + 1, 20, 1.6, BLACK)) for m in (-1, 1)]; s.a(27, 28, 9, 20, 160, (20, 90, 30), 1, 5); s.l([(35, 32), (50, 24), (60, 12)], (240, 90, 110), 1.6); s.o(61, 10, 2.2, BLACK); s.o(59, 7.6, 2, WHITE, 1.2); s.o(63, 7.6, 2, WHITE, 1.2); s.word('FROG|FEAST', 57, 15, 46, 30, 'm', (240, 255, 120), (90, 200, 40), (10, 60, 30), 1.2); return s
def strike(name): s = L((120, 40, 20), (240, 150, 60)); s.o(85, 9, 5, (255, 220, 160)); s.o(93, 15, 2.4, (220, 160, 130)); s.peaks(33, 14, (110, 40, 30), 7); s.b(0, 33, 107, 50, (150, 66, 34)); hover(s, 29, 24, 19, (96, 116, 130)); s.l([(49, 19), (107, 13)], (110, 255, 130), 1); s.word(name, 5, 34, 97, 13, 'i', WHITE, GOLD); return s
game('Hover Strike', 'hoverstrike')(lambda: strike('HOVER STRIKE'))
@game('Hyper Force', 'hyperforce')
def _(): s = L((10, 20, 40), (20, 60, 90)); s.grid(30, (40, 160, 200)); [s.b(x, 4 + k, x + 9, 28, (30, 60, 84)) for k, x in enumerate((50, 62, 74, 86, 98))]; s.a(27, 24, 16, 0, 360, (255, 70, 40), 1.4); s.a(27, 24, 9, 0, 360, (255, 160, 60), 1); [s.l(q, (255, 70, 40), 1.2) for q in ([(7, 24), (20, 24)], [(34, 24), (47, 24)], [(27, 4), (27, 17)], [(27, 31), (27, 44)])]; s.o(27, 24, 2, WHITE); s.word('HYPER|FORCE', 51, 9, 52, 32, 'mi', WHITE, (80, 200, 255)); return s
@game('International Sensible Soccer', 'internationalsensiblesoccer', 'sensiblesoccer')
def _():
    s = L((40, 140, 50), (40, 140, 50)); [s.b(k * 14, 0, k * 14 + 7, 50, (32, 122, 42)) for k in range(8)]; s.l([(53, 0), (53, 50)], WHITE, .7); s.a(53, 25, 15, 0, 360, WHITE, .7)
    for x, y, c in ((12, 36, RED), (30, 41, RED), (84, 38, (50, 90, 230)), (97, 30, (50, 90, 230))): s.o(x, y + 3, 3, (24, 90, 32), 1.4); s.b(x - 2.4, y - 2, x + 2.4, y + 3, c, 1); s.o(x, y - 3, 2, (90, 50, 20))
    soccer(s, 56, 41, 5); s.word('INTERNATIONAL', 14, 3, 79, 7, 's', WHITE); s.word('SENSIBLE|SOCCER', 6, 12, 95, 21, 's', GOLD, (255, 140, 20), (10, 50, 14), 1.2); return s
def soldier(two): s = L((230, 120, 50) if not two else (60, 90, 150), (90, 30, 40) if not two else (190, 200, 210), 4 + two); s.city(44, (60, 30, 44) if not two else (50, 60, 90), hi=20); s.b(0, 44, 107, 50, (50, 40, 44)); mech(s, 27, 24, 16, (120, 134, 150) if not two else (170, 110, 60)); s.word('IRON|SOLDIER', 48, 8, 45 if two else 55, 33, 'm', WHITE, STEEL, (30, 10, 10), 1.2); two and s.word('2', 92, 12, 13, 26, 'm', GOLD, RED); return s
game('Iron Soldier 2', 'ironsoldier2')(lambda: soldier(1)); game('Iron Soldier', 'ironsoldier')(lambda: soldier(0))
@game('I-War', 'iwar')
def _(): s = L((0, 0, 20), (10, 30, 50)); s.grid(26, (30, 220, 160)); [s.b(x, y, x + 7, 28, (20, 90, 100)) for x, y in ((4, 14), (90, 10), (99, 18))]; hover(s, 32, 27, 18, (90, 220, 120)); s.word('I-WAR', 52, 9, 51, 26, 'mi', WHITE, (60, 240, 180)); return s
@game('Kasumi Ninja', 'kasumininja', 'kasumi')
def _(): s = L((40, 10, 20), (150, 20, 30)); s.o(80, 14, 11, (250, 220, 170)); s.p([(56, 50), (62, 38), (98, 38), (104, 50)], (30, 8, 14)); s.p([(56, 38), (80, 28), (104, 38)], (30, 8, 14)); s.shape(26, 25, 19, [(math.cos(k * pi / 4 + (0 if k % 2 else .18)) * (1 if k % 2 else .32), math.sin(k * pi / 4 + (0 if k % 2 else .18)) * (1 if k % 2 else .32)) for k in range(8)], STEEL, BLACK, .7); s.o(26, 25, 3, (60, 10, 14)); s.word('KASUMI|NINJA', 46, 12, 57, 30, 'r', WHITE, (255, 90, 60), (30, 0, 6), 1.2); return s
@game('Missile Command 3D', 'missilecommand')
def _(): s = L((4, 4, 24), (60, 20, 60), 2); s.stars(30); [(s.l([(a, 0), (b, y)], c, .8), s.burst(b, y, r, c)) for a, b, y, r, c in ((30, 14, 17, 9, (255, 110, 30)), (60, 42, 12, 7, (120, 220, 255)), (107, 90, 14, 10, (255, 200, 40)))]; s.city(50, (40, 90, 150), (240, 240, 140), 4, 10); s.word('MISSILE|COMMAND', 10, 18, 72, 23, 'i', WHITE, (255, 170, 50)); s.word('3D', 84, 26, 20, 15, 'mi', (120, 240, 255), (50, 90, 255)); return s
@game('NBA Jam: Tournament Edition', 'nbajam')
def _(): s = L((20, 20, 110), (230, 60, 40)); s.b(0, 42, 107, 50, (200, 130, 70)); [s.glow(x, y, r, c) for x, y, r, c in ((22, 14, 15, (200, 80, 0)), (14, 8, 10, (190, 90, 0)))]; s.p([(8, 24), (4, 4), (14, 10), (18, 0), (26, 9), (36, 2), (38, 22)], (255, 150, 20)); s.p([(12, 24), (11, 10), (18, 14), (24, 7), (32, 12), (34, 24)], (255, 230, 80)); hoopball(s, 23, 27, 14); s.word('NBA JAM', 42, 6, 61, 22, 'i', WHITE, GOLD, (20, 10, 70), 1.3); s.word('TOURNAMENT|EDITION', 47, 30, 52, 15, 's', WHITE, None, (110, 10, 30)); return s
@game('Painter', 'painter')
def _():
    s = L((240, 240, 246), (210, 214, 230), 8); cs = (RED, (50, 180, 90), (50, 110, 240), (250, 200, 40))
    for r in range(4):
        for k in range(9): s.b(k * 12 + 1, r * 12.5 + 1, k * 12 + 11, r * 12.5 + 11.5, cs[(r * 3 + k) % 4] if s.r.random() < .55 else (225, 228, 238))
    s.b(6, 6, 34, 18, (250, 160, 30), 2); s.l([(34, 12), (41, 12), (41, 24), (22, 24), (22, 30)], (90, 90, 100), 1.4); s.b(19.5, 30, 24.5, 46, (90, 50, 30), 1.6); s.word('PAINTER', 38, 17, 65, 18, 'm', WHITE, None, (30, 30, 60), 1.4); return s
@game('Phase Zero', 'phasezero')
def _(): s = L((60, 90, 150), (240, 200, 150)); s.peaks(38, 24, (90, 80, 110), 5, (235, 240, 250)); s.b(0, 38, 107, 50, (100, 90, 70)); hover(s, 28, 30, 17, (90, 100, 70)); s.word('PHASE|ZERO', 53, 8, 49, 32, 'x', WHITE, (255, 190, 80)); return s
@game('Pinball Fantasies', 'pinballfantasies')
def _(): s = L((60, 10, 100), (200, 30, 120)); [(s.o(x, y, 7, c, line=WHITE, w=1), s.o(x, y, 3, WHITE)) for x, y, c in ((12, 12, RED), (30, 9, (50, 190, 250)), (22, 26, GOLD))]; s.l([(6, 38), (21, 44)], GOLD, 4); s.l([(46, 38), (31, 44)], GOLD, 4); s.ball(38, 24, 5.4, (220, 226, 236)); s.word('PINBALL', 48, 7, 55, 17, 'i', WHITE, (255, 230, 90)); s.word('FANTASIES', 50, 27, 53, 14, 'ri', (120, 240, 255), (90, 120, 255)); return s
@game('Pitfall: The Mayan Adventure', 'pitfall')
def _():
    s = L((250, 180, 80), (150, 200, 110)); [s.b(18 + k * 4, 34 - k * 5, 60 - k * 4 - 6, 40 - k * 5, mix((150, 130, 90), WHITE, k * .05)) for k in range(5)]; s.b(31, 9, 41, 15, (120, 100, 70)); s.b(34, 11, 38, 15, BLACK); s.p([(32, 40), (34, 15), (38, 15), (40, 40)], (110, 92, 64)); s.b(0, 40, 107, 50, (30, 90, 40)); [s.o(x, 0, 13, (30, 110, 40), 7) for x in (0, 22, 88, 107)]; s.l([(8, 0), (10, 14), (6, 30)], (60, 130, 40), 1.6)
    s.word('PITFALL', 40, 10, 64, 20, 'r', GOLD, (220, 70, 20), (60, 20, 0), 1.3); s.word('THE MAYAN ADVENTURE', 42, 33, 60, 7, 's', WHITE, None, (20, 50, 20)); return s
@game('Power Drive Rally', 'powerdriverally', 'powerdrive')
def _(): s = L((20, 30, 70), (90, 70, 110)); s.hills(28, 3, (20, 40, 34)); s.p([(50, 28), (58, 28), (107, 46), (107, 50), (0, 50), (0, 44)], (130, 96, 62)); s.p([(44, 30), (107, 18), (107, 42)], (150, 140, 110)); car(s, 27, 34, 19, (40, 110, 230)); s.b(16, 33, 34, 35.5, WHITE); s.word('POWER DRIVE', 5, 4, 90, 15, 'i', WHITE, (255, 200, 60)); s.word('RALLY', 58, 29, 44, 16, 'i', RED, (150, 0, 10), WHITE); return s
def protect(se): s = L((10, 0, 40), (120, 30, 90) if not se else (20, 100, 120), 5); s.stars(30, 30); s.a(30, 46, 28, 180, 360, (120, 220, 255), 1.2); s.a(30, 46, 25, 180, 360, (60, 130, 220), .7); s.city(48, (40, 46, 80), (250, 230, 120), 5, 15); s.shape(28, 12, 12, [(-1, 0), (-.6, -.4), (.2, -.3), (1, .1), (.2, .3), (-.8, .3)], (220, 224, 236), BLACK, .5); s.l([(41, 13), (70, 13)], (120, 255, 120), 1); s.word('PROTECTOR', 24, 18, 80, 15, 'i', WHITE, (255, 170, 60)); se and s.word('SPECIAL EDITION', 40, 35, 60, 8, 's', GOLD); return s
game('Protector: Special Edition', 'protectorspecialedition', 'protectorse')(lambda: protect(1)); game('Protector', 'protector')(lambda: protect(0))
@game('Raiden', 'raiden')
def _(): s = L((30, 100, 60), (20, 70, 90), 3); [s.b(x, y, x + 13, y + 9, (54, 122, 72)) for x, y in ((3, 4), (38, 31), (88, 5), (70, 36))]; s.l([(25, 0), (25, 14)], (120, 220, 255), 3); s.l([(17, 4), (17, 18)], GOLD, 1.2); s.l([(33, 4), (33, 18)], GOLD, 1.2); s.shape(25, 28, 16, [(-y, -x) if 0 else (y, -x) for x, y in SHIP], (220, 40, 40), BLACK, .6); s.shape(25, 27, 8, [(y, -x) for x, y in SHIP], (240, 240, 246)); s.burst(92, 38, 9, (255, 130, 20)); s.word('RAIDEN', 43, 12, 61, 21, 'ri', WHITE, (255, 90, 50), (20, 10, 40), 1.3); return s
@game('Rayman', 'rayman')
def _():
    s = L((90, 60, 190), (250, 150, 190)); [s.o(x, y, r, c) for x, y, r, c in ((8, 48, 13, (60, 160, 90)), (30, 52, 14, (50, 140, 80)), (60, 52, 12, (60, 160, 90)), (90, 50, 14, (50, 140, 80)))]; [s.o(x, y, 5, (190, 120, 230), 3) for x, y in ((90, 8), (70, 13))]
    for x, y, m in ((13, 21, 1), (37, 17, -1)): s.b(x - 6, y - 5, x + 6, y + 6, WHITE, 4); [s.b(x - 6 + k * 4.2, y - 10, x - 2.6 + k * 4.2, y, WHITE, 1.7) for k in range(3)]; s.b(x + m * 7 - 2, y - 3, x + m * 7 + 2, y + 4, WHITE, 1.8); s.a(x, y, 4, 20, 160, (170, 170, 200), .7)
    s.o(25, 31, 3, GOLD); s.word('RAYMAN', 38, 18, 65, 21, 'm', GOLD, (250, 90, 30), (60, 10, 90), 1.4); return s
@game('Ruiner Pinball', 'ruinerpinball', 'ruiner')
def _(): s = L((250, 130, 20), (130, 20, 10)); s.glow(27, 14, 18, (110, 70, 0)); [s.o(x, y, r, c, ry) for x, y, r, ry, c in ((27, 13, 19, 9, (255, 210, 90)), (17, 11, 9, 7, (255, 236, 150)), (34, 10, 10, 7, (255, 226, 130)))]; s.p([(22, 18), (32, 18), (35, 42), (44, 50), (10, 50), (19, 42)], (255, 190, 70)); s.o(27, 28, 14, None, 3, (255, 226, 130), 1.2); s.ball(27, 39, 8, (214, 220, 232)); s.word('RUINER', 46, 7, 57, 20, 'x', WHITE, (255, 220, 90), (70, 0, 0), 1.3); s.word('PINBALL', 50, 30, 50, 14, 'i', (255, 230, 120), None, (70, 0, 0)); return s
@game('Skyhammer', 'skyhammer')
def _(): s = L((20, 10, 50), (240, 110, 70), 6); [s.p([(x0, 50), (x0, y), (x1, y + 4 * m), (x1, 50)], c) for x0, x1, y, m, c in ((0, 20, 0, 1, (40, 36, 80)), (20, 32, 10, 1, (60, 46, 96)), (107, 88, 0, 1, (40, 36, 80)), (88, 76, 9, 1, (60, 46, 96)))]; [s.b(x, y, x + 1.6, y + 2, (250, 220, 120)) for x in (3, 8, 13, 24, 28, 79, 84, 92, 97, 102) for y in (15, 21, 27, 33, 39) if s.r.random() < .7]; s.shape(54, 38, 15, [(y, -x) for x, y in SHIP], STEEL, BLACK, .6); s.o(54, 46, 3, (120, 220, 255)); s.word('SKYHAMMER', 5, 8, 97, 17, 'mi', WHITE, (255, 190, 90), (20, 0, 40), 1.2); return s
@game('Soccer Kid', 'soccerkid')
def _(): s = L((70, 170, 250), (190, 230, 255)); s.ball(24, 28, 19, (40, 120, 230)); [s.p([(24 + a, 28 + b) for a, b in q], (70, 180, 80)) for q in ([(-13, -8), (-4, -13), (1, -7), (-5, 0), (-9, 4), (-14, 0)], [(4, -2), (12, -6), (15, 2), (9, 12), (5, 7)])]; soccer(s, 40, 13, 8); s.word('SOCCER|KID', 50, 10, 53, 33, 'm', GOLD, (250, 110, 30), (20, 30, 110), 1.3, 4); return s
@game('Space War 2000', 'spacewar')
def _(): s = L((0, 0, 10), (10, 0, 40), 8); s.stars(70); s.burst(28, 25, 10, (255, 200, 60)); s.a(28, 25, 20, 20, 150, (90, 90, 160), .6); s.a(28, 25, 20, 200, 330, (90, 90, 160), .6); s.shape(12, 11, 8, SHIP, (90, 230, 120), BLACK, .4, -.6); s.shape(44, 40, 8, SHIP, (240, 90, 80), BLACK, .4, 2.6); s.word('SPACE WAR', 45, 8, 58, 14, 'mi', WHITE, (120, 180, 255)); s.word('2000', 54, 25, 46, 16, 'mi', GOLD, (255, 100, 40)); return s
@game('Super Burnout', 'superburnout')
def _(): s = L((40, 150, 240), (250, 220, 150)); s.hills(26, 2, (70, 140, 80)); s.p([(56, 26), (64, 26), (107, 50), (0, 50)], (84, 84, 94)); [s.l([(48 - k * 1.5, 18 + k * 6), (60 + k * 6, 18 + k * 6)], WHITE, .6) for k in range(4)]; bike(s, 26, 31, 20, RED); s.word('SUPER', 52, 3, 50, 12, 'i', WHITE, None, (10, 40, 110)); s.word('BURNOUT', 46, 19, 58, 17, 'i', (255, 230, 60), (240, 60, 20), (60, 0, 20), 1.3); return s
@game('Supercross 3D', 'supercross')
def _(): s = L((20, 20, 60), (90, 60, 120)); [s.glow(x, 3, 7, (150, 150, 110)) for x in (10, 53, 96)]; s.p([(0, 40), (24, 32), (46, 40), (75, 33), (107, 42), (107, 50), (0, 50)], (140, 86, 44)); bike(s, 27, 20, 16, (60, 200, 80), -.35); [s.o(12 - k * 2, 33 + k % 3, 1.3, (170, 110, 60)) for k in range(5)]; s.word('SUPERCROSS', 42, 13, 61, 14, 'i', WHITE, GOLD); s.word('3D', 82, 30, 21, 15, 'mi', (120, 240, 255), (50, 90, 255)); return s
@game('Syndicate', 'syndicate')
def _():
    s = L((8, 14, 30), (20, 60, 80), 6)
    for x, y, h in ((14, 30, 22), (34, 38, 26), (60, 30, 20), (82, 36, 26), (100, 28, 22)): s.p([(x - 9, y - h + 5), (x, y - h), (x + 9, y - h + 5), (x, y - h + 10)], (70, 120, 140)); s.p([(x - 9, y - h + 5), (x, y - h + 10), (x, y + 16), (x - 9, y + 11)], (24, 50, 70)); s.p([(x + 9, y - h + 5), (x, y - h + 10), (x, y + 16), (x + 9, y + 11)], (38, 76, 96))
    s.o(24, 14, 4.4, (230, 190, 160)); s.p([(18, 20), (30, 20), (35, 50), (13, 50)], (20, 20, 26), (0, 0, 0)); s.b(20, 12.4, 28.4, 14.6, (240, 40, 40)); s.b(29, 28, 44, 30.5, (90, 90, 100)); s.word('SYNDICATE', 38, 17, 66, 17, 'x', WHITE, (110, 220, 240), (0, 10, 20), 1.3); return s
def tempest(name): s = L((0, 0, 12), (20, 0, 40), 4); s.stars(30); web(s, 30, 25, (255, 230, 60), (70, 90, 255)); s.p([(3, 28), (9, 22), (14, 27), (9, 25)], (255, 240, 60)); s.l([(12, 25), (27, 25)], WHITE, .8); [s.p([(x - 3, y - 2), (x + 3, y + 2), (x + 3, y - 2), (x - 3, y + 2)], RED) for x, y in ((40, 13), (36, 33))]; s.word('TEMPEST', 48, 7, 56, 17, 'mi', (255, 240, 120), (255, 80, 60), (30, 0, 60)); s.word(name, 56, 26, 44, 17, 'mi', (120, 250, 255), (70, 90, 255), (30, 0, 60)); return s
@game('AvP: The Easy Version', 'avpeasy', 'avptheeasy', 'alienvspredatoreasy', 'alienvspredatortheeasy')
def _(): s = next(f for n, _, f in T if n == 'Alien vs Predator')(); s.b(0, 42, 107, 50, (150, 230, 60)); s.word('THE EASY VERSION', 10, 42.8, 87, 6.4, 's', (10, 30, 10), (10, 40, 14), (190, 250, 120), .6); return s
game('Tempest 2026', 'tempest2026')(lambda: tempest('2026')); game('Tempest 2000', 'tempest')(lambda: tempest('2000'))
@game('Theme Park', 'themepark')
def _():
    s = L((90, 190, 250), (220, 244, 255)); s.hills(42, 1, (90, 190, 80)); s.l([(24, 22), (14, 46)], (230, 230, 240), 1.4); s.l([(24, 22), (34, 46)], (230, 230, 240), 1.4); s.a(24, 22, 17, 0, 360, RED, 1.4)
    for k in range(8): a = k * pi / 4 + .2; q = (24 + 17 * math.cos(a), 22 + 17 * math.sin(a)); s.l([(24, 22), q], (240, 240, 250), .8); s.b(q[0] - 2.4, q[1], q[0] + 2.4, q[1] + 4, (GOLD, (60, 120, 240), (60, 200, 90), (240, 90, 200))[k % 4], 1)
    s.word('THEME|PARK', 48, 6, 55, 35, 'm', GOLD, (250, 90, 60), (40, 40, 120), 1.4); return s
@game('Total Carnage', 'totalcarnage')
def _(): s = L((230, 170, 90), (190, 110, 50), 3); s.burst(22, 22, 20, (255, 90, 10)); s.burst(94, 37, 11, (255, 110, 20)); [s.b(4 + k * 8, 37, 9 + k * 8, 47, (220, 170, 50), 0) or s.p([(4 + k * 8, 37), (6.5 + k * 8, 31), (9 + k * 8, 37)], (200, 110, 50)) for k in range(5)]; s.word('TOTAL|CARNAGE', 38, 5, 64, 31, 'x', WHITE, (255, 230, 60), (120, 10, 0), 1.4, 4); return s
@game('Towers II', 'towersii', 'towers2', 'towers')
def _(): s = L((20, 20, 70), (150, 90, 150), 3); s.stars(30, 25); s.o(84, 10, 6, (250, 244, 210)); [(s.b(x - w, y, x + w, 50, c), s.p([(x - w - 2, y), (x, y - 13), (x + w + 2, y)], (130, 40, 60)), s.b(x - 1.4, y + 6, x + 1.4, y + 11, GOLD, 1)) for x, y, w, c in ((14, 20, 6, (90, 88, 110)), (36, 16, 7, (110, 106, 128)))]; s.b(0, 44, 107, 50, (30, 40, 40)); s.word('TOWERS II', 45, 14, 59, 15, 'r', GOLD, (230, 110, 50)); s.word('PLIGHT OF THE|STARGAZER', 50, 31, 50, 13, 's', WHITE); return s
@game('Trevor McFur in the Crescent Galaxy', 'trevormcfur', 'crescentgalaxy')
def _(): s = L((10, 0, 40), (90, 20, 110), 6); s.stars(60); s.o(27, 25, 19, (250, 210, 110)); s.o(34, 21, 16.5, (46, 10, 74)); s.shape(37, 24, 11, SHIP, (200, 206, 224), BLACK, .5, -.2); s.word('TREVOR McFUR', 48, 5, 54, 9, 's', WHITE); s.word('CRESCENT|GALAXY', 47, 17, 57, 26, 'mi', GOLD, (250, 90, 90), (30, 0, 60), 1.2); return s
@game('Troy Aikman NFL Football', 'troyaikman')
def _(): s = L((160, 190, 230), (230, 240, 250)); pitch(s, 30); [s.l([(0, y), (107, y)], WHITE, .5) for y in (33, 38, 45)]; goalposts(s, 92, 34, 18); football(s, 27, 22, 16, -.4); s.word('TROY AIKMAN', 40, 3, 45, 10, 'i', (20, 40, 120), None, WHITE); s.word('NFL FOOTBALL', 24, 27, 79, 17, 'i', WHITE, (190, 214, 250), (10, 30, 90), 1.3); return s
@game('Ultra Vortek', 'ultravortek')
def _():
    s = L((10, 0, 20), (50, 0, 40))
    for k in range(150): t = k / 150; [s.o(28 + 24 * t * math.cos(t * 11 + a), 25 + 22 * t * math.sin(t * 11 + a), .6 + 2 * t, mix((255, 240, 160), c, t)) for a, c in ((0, (230, 30, 40)), (2.1, (240, 120, 20)), (4.2, (140, 20, 180)))]
    s.word('ULTRA|VORTEK', 47, 9, 57, 32, 'mi', WHITE, (255, 100, 40), (40, 0, 20), 1.2); return s
@game("Val d'Isere Skiing and Snowboarding", 'valdisere')
def _(): s = L((40, 120, 230), (180, 220, 255), 5); s.peaks(44, 36, (110, 130, 180), 4, WHITE); s.p([(0, 32), (107, 48), (107, 50), (0, 50)], WHITE); s.l([(10, 39), (40, 43)], RED, 1.4); s.l([(26, 37), (23, 30), (27, 24)], (30, 40, 90), 3.4); s.l([(26, 27), (33, 30)], (240, 180, 30), 2); s.o(28.5, 20.5, 3, RED); s.word("VAL D'ISERE", 34, 7, 69, 17, 'i', (20, 40, 130), (20, 90, 200), WHITE, 1.3); s.word('SKIING AND|SNOWBOARDING', 48, 27, 54, 15, 's', RED, None, WHITE); return s
@game("White Men Can't Jump", 'whitemencantjump', 'whitemen')
def _(): s = L((60, 170, 240), (250, 220, 140)); s.city(40, (200, 130, 90), lo=8, hi=18); s.b(0, 40, 107, 50, (90, 100, 110)); hoop(s, 23, 20, 14); hoopball(s, 41, 9, 6); s.word("WHITE MEN|CAN'T JUMP", 42, 15, 62, 27, 'i', WHITE, (255, 230, 90), (30, 30, 90), 1.2); return s
@game('Wolfenstein 3D', 'wolfenstein')
def _():
    s = L((60, 66, 90), (40, 44, 64), 4)
    for r in range(6):
        for k in range(-1, 9): x = k * 13 + (r % 2) * 6.5; v = s.r.randint(-10, 12); s.b(x, r * 8.6, x + 12.2, r * 8.6 + 7.8, (84 + v, 94 + v, 130 + v))
    s.glow(27, 14, 13, (120, 70, 0)); s.b(25, 20, 29, 44, (110, 70, 40), 1); s.p([(20, 21), (34, 21), (31, 26), (23, 26)], (70, 70, 80)); s.p([(20, 20), (21, 11), (25, 13), (28, 2), (31, 12), (35, 10), (34, 20)], (255, 140, 20)); s.p([(23, 20), (25, 14), (28, 8), (30, 15), (31, 20)], (255, 236, 120)); s.word('WOLFENSTEIN', 38, 10, 66, 16, 'r', (255, 90, 60), (160, 10, 10), (10, 10, 20), 1.2); s.word('3D', 60, 29, 26, 16, 'm', WHITE, STEEL); return s
@game('Worms', 'worms')
def _():
    s = L((60, 40, 140), (240, 130, 150)); s.hills(37, 4, (150, 90, 50), 14, 1); s.hills(35.5, 4, (110, 200, 70), 14, 1); s.hills(38, 4, (150, 90, 50), 14, 1); [s.o(4 + t * .62, 38 - 13 * abs(math.sin(t / 9.2)) * (1 if t < 29 else 1.2), 3.6, (240, 160, 150) if t % 4 else (214, 126, 122)) for t in range(0, 47)]
    s.o(32, 20, 6.6, (246, 172, 160)); s.p([(25, 17), (39, 14), (39, 17.5), (26, 20)], RED); s.p([(26, 18), (19, 14), (20, 20)], RED); [(s.o(32.5 + m * 2.8, 21.5, 2.4, WHITE, 2.9), s.o(33.4 + m * 2.8, 22, 1.1, BLACK)) for m in (-1, 1)]; s.word('WORMS', 44, 10, 60, 23, 'm', (255, 236, 90), (250, 110, 40), (70, 10, 60), 1.5, 3); return s
@game('Zero 5', 'zero5')
def _(): s = L((0, 4, 20), (0, 40, 70), 9); s.stars(40); [s.a(28, 25, r, 0, 360, mix((0, 60, 90), (90, 240, 255), 1 - r / 26), 1, r * .8) for r in (6, 11, 17, 24)]; s.burst(28, 25, 6, (120, 220, 255)); s.shape(42, 35, 10, SHIP, (240, 180, 60), BLACK, .5, 3.7); s.l([(36, 31), (30, 27)], RED, 1); s.word('ZERO 5', 48, 11, 55, 25, 'mi', WHITE, (90, 200, 255), (0, 10, 40), 1.3); return s
@game('Zool 2', 'zool')
def _(): s = L((250, 110, 180), (255, 220, 130)); [(s.o(x, y, r, c), s.a(x, y, r * .6, 0, 300, WHITE, 1)) for x, y, r, c in ((8, 43, 7, RED), (48, 45, 6, (60, 180, 250)), (100, 8, 6, (120, 210, 80)))]; s.o(27, 24, 13, (60, 170, 60), 12); s.b(13, 18, 41, 27, (24, 40, 30), 4); [s.p([(27 + m * 2, 21), (27 + m * 10, 19), (27 + m * 9, 25), (27 + m * 3, 25)], (255, 250, 200)) for m in (-1, 1)]; [s.o(27 + m * 6, 22.5, 1.4, BLACK) for m in (-1, 1)]; [s.l([(27 + m * 5, 13), (27 + m * 9, 5)], (40, 130, 40), 1.4) for m in (-1, 1)]; s.p([(40, 22), (50, 18), (48, 25)], (24, 40, 30)); s.word('ZOOL', 48, 9, 38, 28, 'm', (120, 240, 100), (20, 140, 60), (30, 10, 60), 1.4); s.word('2', 87, 12, 16, 25, 'm', RED, (150, 0, 60), WHITE, 1.2); return s
@game('Zoop', 'zoop')
def _():
    s = L((30, 20, 90), (110, 30, 140)); sh = ([(math.cos(k * pi / 8), math.sin(k * pi / 8)) for k in range(16)], [(0, -1), (1, .8), (-1, .8)], [(-.8, -.8), (.8, -.8), (.8, .8), (-.8, .8)], [(0, -1.1), (1.1, 0), (0, 1.1), (-1.1, 0)]); cs = ((255, 90, 90), (90, 220, 120), (90, 160, 255), GOLD)
    for r in range(4):
        for k in range(4): s.shape(7 + k * 12, 7 + r * 12, 4.6, sh[(r + k * 3) % 4], cs[(r + k * 3) % 4], WHITE, .8)
    s.word('ZOOP', 50, 11, 54, 27, 'm', WHITE, (255, 230, 90), (60, 0, 60), 1.4, -4); return s

def corners(im, w, h, r):                                  # the upper corners are round, as on the cartridge
    m = Image.new('L', (w * 8, h * 8)); d = ImageDraw.Draw(m); d.rounded_rectangle((0, 0, w * 8 - 1, h * 16), r * 8, fill=255); return np.asarray(m.resize((w, h), Image.LANCZOS)) > 110
def word16(rgb): a = np.asarray(rgb).astype(int); v = a[..., 0] >> 3 << 11 | a[..., 2] >> 3 << 6 | a[..., 1] >> 2; v[v == 0] = 1; return v
PLAIN = [((20, 60, 130), (6, 16, 50)), ((130, 30, 40), (40, 6, 16)), ((20, 110, 70), (4, 34, 26)), ((110, 60, 140), (30, 10, 50)), ((150, 90, 30), (50, 24, 6)), ((60, 70, 84), (18, 20, 28))]
def plain(a, b):                                          # for games without a label: their name is written on it by cards.h, colours 254 and 255
    s = L(a, b); [s.p([(x, 0), (x + 9, 0), (x - 21, 50), (x - 30, 50)], mix(a, b, .35)) for x in range(8, 150, 24)]; s.b(0, 0, 107, 3.4, mix(a, WHITE, .45)); s.b(0, 46.6, 107, 50, mix(a, WHITE, .3)); return s.im
def pack(im, own=0):                                             # an RGB picture of any size -> the bytes of a label
    big = im.resize((LW, LH), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 0)); small = im.resize((TW, TH), Image.LANCZOS); both = Image.new('RGB', (LW, LH + TH)); both.paste(big); both.paste(small, (0, LH)); both.paste(big.crop((TW, 0, LW, TH)), (TW, LH))
    q = both.quantize(253 if own else 255, Image.Quantize.MEDIANCUT, dither=0); pal = np.array(q.getpalette()[:765] + [0] * 765)[:765].reshape(255, 3); a = np.asarray(q) + 1
    if own: pal[253], pal[254] = (6, 6, 10), (255, 255, 255)
    b = np.where(corners(0, LW, LH, 3), a[:LH], 0); t = np.where(corners(0, TW, TH, 2), a[LH:, :TW], 0)
    return b''.join((np.concatenate([[0], word16(pal * k // 100)]).astype('>u2').tobytes() for k in (100, 72))) + b.astype('u1').tobytes() + t.astype('u1').tobytes() + bytes(2)
def font():                                               # 1 bit letters for those names: C tables
    f = ImageFont.truetype(FONT['s'], 13); hi = 14; wide, rows = [], []
    for c in range(32, 127):
        w = max(3, round(f.getlength(chr(c)))) + 1; m = Image.new('L', (16, hi)); ImageDraw.Draw(m).text((1, 11), chr(c), font=f, fill=255, anchor='ls'); a = np.asarray(m) > 110; wide.append(min(15, w)); rows.append([sum(1 << (15 - x) for x in range(14) if a[y, x]) for y in range(hi)])
    return f'#define FONT_HIGH {hi}\nstatic const uint8_t font_wide[95] = {{ ' + ', '.join(map(str, wide)) + ' };\nstatic const uint16_t font_bits[95][FONT_HIGH] = {\n' + ',\n'.join('    { ' + ', '.join(map(hex, r)) + ' }' for r in rows) + ' };\n'
SIZE = 1024 + LW * LH + TW * TH + 2                      # a multiple of 4
def show(data): p = np.frombuffer(data[:512], '>u2').astype(int); rgb = np.dstack([(p >> 11) * 8, (p & 63) * 4, (p >> 6 & 31) * 8])[0].astype('u1'); return Image.fromarray(rgb[np.frombuffer(data[1024:1024 + LW * LH], 'u1').reshape(LH, LW)])
def main():
    from multiprocessing import Pool
    B.mkdir(exist_ok=True)
    with Pool(8) as pool: data = pool.map(one, range(len(T) + len(PLAIN) + 3))
    (B / 'labels.bin').write_bytes(b''.join(data)); keys = [(k, i) for i, (_, ks, _) in enumerate(T) for k in ks]; keys.sort(key=lambda k: -len(k[0]))      # the longest first: ironsoldier2 before ironsoldier
    (P / 'card_labels.h').write_text('/* made by tools/labels.py */\n' + f'#define LABEL_SIZE {SIZE}u\n#define LABELS {len(T)}\n#define PLAIN_LABELS {len(PLAIN)}\n#define LABEL_W {LW}\n#define LABEL_H {LH}\n#define LABEL_SW {TW}\n#define LABEL_SH {TH}\n' + font() + 'static const char *const label_name[LABELS] = {\n' + ',\n'.join(f'    "{n}"' for n, _, _ in T) + ' };\nstatic const struct { const char *key; uint8_t label; } label_key[] = {\n' + '\n'.join(f'    {{ "{k}", {i} }},' for k, i in keys) + '\n    { 0, 0 } };\n')
    sheet = Image.new('RGB', (8 * (LW * 2 + 6), math.ceil(len(data) / 8) * (LH * 2 + 6)), (60, 60, 60)); [sheet.paste(show(d).resize((LW * 2, LH * 2), 0), (i % 8 * (LW * 2 + 6), i // 8 * (LH * 2 + 6))) for i, d in enumerate(data)]; sheet.save(B / 'labels.png'); print(len(T), 'labels,', len(data) * SIZE // 1024, 'KB')
def one(i): k = i - len(T); return pack(T[i][2]().im) if k < 0 else pack(plain(*PLAIN[k]), 1) if k < len(PLAIN) else pack(Image.open(B / f'own{k - len(PLAIN)}.png').convert('RGB'))
if __name__ == '__main__': main()
