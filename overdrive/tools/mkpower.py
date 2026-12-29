#!/usr/bin/env python3
"""The power-on picture before a game (power.h): build/pw_*.bin, power_art.s, power_art.h, sounds/roar.wav, sounds/chime.wav. All drawn and computed here, nothing is taken from the console:
a red word with claw marks, silver letters that tumble, a cube with a jaguar's head on each side. 8 bit pictures, colour 0 stays out, each group with 256 colours."""
import math, wave
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
P = Path(__file__).resolve().parent.parent; B = P / 'build'; N = '/usr/share/fonts/google-noto/Noto'; S = 4; TURNS, SPINS = 12, 12; TOP_Y, TOP_H = 10, 32; CUBE, LET, WW, WH = 96, 44, 256, 62
def rot(ax, ay, az):
    c, s = math.cos, math.sin; X = np.array([[1, 0, 0], [0, c(ax), -s(ax)], [0, s(ax), c(ax)]]); Y = np.array([[c(ay), 0, s(ay)], [0, 1, 0], [-s(ay), 0, c(ay)]]); Z = np.array([[c(az), -s(az), 0], [s(az), c(az), 0], [0, 0, 1]]); return X @ Y @ Z
def quad(to, tex, pts, light):                             # a picture onto four points (as seen), with perspective
    w, h = tex.size; A = []; b = []
    for (x, y), (u, v) in zip(pts, ((0, 0), (w, 0), (w, h), (0, h))): A += [[x, y, 1, 0, 0, 0, -u * x, -u * y], [0, 0, 0, x, y, 1, -v * x, -v * y]]; b += [u, v]
    q = tex.transform(to.size, Image.PERSPECTIVE, np.linalg.solve(np.array(A, float), np.array(b, float)), Image.BICUBIC); a = np.asarray(q).astype(float); a[..., :3] = np.clip(a[..., :3] * light, 0, 255)
    m = Image.new('L', to.size); ImageDraw.Draw(m).polygon([tuple(p) for p in pts], fill=255); al = np.minimum(a[..., 3], np.asarray(m)); to.paste(Image.fromarray(a[..., :3].astype('uint8')), (0, 0), Image.fromarray(al.astype('uint8')))
def head():                                                # one side of the cube: a jaguar, roaring
    n = 512; im = Image.new('RGBA', (n, n)); g = np.linspace(0, 1, n); a = np.zeros((n, n, 4), 'uint8'); r = np.hypot(*np.meshgrid(g - .5, g - .5)); a[..., 0] = np.clip(120 - 170 * r, 14, 255); a[..., 1] = 6; a[..., 2] = np.clip(24 - 20 * r, 6, 255); a[..., 3] = 255; im = Image.fromarray(a); d = ImageDraw.Draw(im)
    def both(p, fill): d.polygon([(256 + x, y) for x, y in p], fill=fill); d.polygon([(256 - x, y) for x, y in p], fill=fill)
    def spot(x, y, r, fill=(48, 20, 8)):
        for s in (1, -1): d.ellipse((256 + s * x - r, y - r * .8, 256 + s * x + r, y + r * .8), fill=fill)
    both([(60, 120), (118, 52), (172, 62), (178, 150), (150, 200)], (150, 78, 14)); both([(90, 118), (124, 78), (152, 86), (152, 148)], (52, 22, 14))
    both([(0, 92), (70, 100), (138, 150), (172, 238), (160, 318), (112, 392), (70, 452), (0, 470)], (232, 146, 30)); both([(0, 92), (34, 96), (22, 210), (0, 230)], (250, 184, 66)); both([(172, 238), (160, 318), (112, 392), (128, 300)], (186, 100, 18))
    both([(0, 262), (44, 268), (92, 300), (88, 352), (40, 352), (0, 330)], (252, 226, 178))                                                                   # muzzle
    both([(0, 340), (56, 348), (74, 360), (62, 420), (34, 446), (0, 450)], (40, 6, 10)); both([(0, 398), (30, 400), (34, 436), (0, 444)], (206, 62, 70))         # mouth, tongue
    both([(30, 346), (58, 348), (48, 404)], (255, 252, 236)); both([(30, 444), (50, 430), (42, 394)], (255, 252, 236)); both([(0, 346), (26, 346), (24, 358), (0, 358)], (255, 252, 236))
    both([(0, 256), (40, 258), (34, 282), (12, 302), (0, 304)], (74, 26, 24)); both([(0, 302), (5, 302), (5, 344), (0, 344)], (74, 26, 24))                    # nose
    both([(36, 222), (72, 196), (118, 190), (106, 220), (66, 236)], (24, 10, 8)); both([(50, 220), (76, 203), (106, 197), (97, 215), (68, 228)], (190, 246, 60)); both([(74, 200), (88, 198), (84, 224), (76, 226)], (10, 16, 6)); both([(30, 196), (76, 172), (128, 172), (122, 186), (70, 192), (40, 214)], (60, 24, 8))
    for x, y, q in ((18, 118, 9), (44, 134, 11), (20, 150, 10), (76, 142, 11), (50, 162, 9), (104, 160, 10), (18, 182, 8), (136, 204, 11), (148, 240, 11), (124, 244, 10), (142, 276, 10), (116, 276, 9), (134, 310, 9), (112, 338, 9), (104, 368, 8), (60, 300, 4), (70, 316, 4), (52, 322, 4)): spot(x, y, q)
    d.rectangle((0, 0, n - 1, n - 1), outline=(226, 40, 26), width=20); d.rectangle((20, 20, n - 21, n - 21), outline=(90, 8, 8), width=7); return im
def project(v, k, n): z = 5 + v[2]; return (n / 2 + v[0] / z * k, n / 2 + v[1] / z * k)
def cube(i, tex, top=0):                                   # a quarter turn in TURNS pictures; seen from a little above. top: the mask has only the upper side
    n = CUBE * S; im = Image.new('RGB', (n, n)); mask = Image.new('L', (n, n)); R = rot(.52, 0, 0) @ rot(0, i / TURNS * math.pi / 2, 0) ; faces = []
    for ax in range(3):
        for s in (1, -1):
            f = np.zeros(3); f[ax] = s; up = np.array([0, -1., 0]) if ax != 1 else np.array([0, 0, 1.]); side = np.cross(up, f); c = [f + up * a + side * b for a, b in ((1, 1), (1, -1), (-1, -1), (-1, 1))]; faces.append((R @ f, [R @ v for v in c]))
    for nrm, c in faces:
        mid = np.mean(c, 0) + np.array([0, 0, 5])
        if nrm @ mid >= 0: continue
        pts = [project(v, n * 1.42, n) for v in c]; light = .5 + .75 * max(0, nrm @ np.array([-.38, -.5, -.78]))
        a, b = np.subtract(pts[1], pts[0]), np.subtract(pts[2], pts[1])
        if a[0] * b[1] - a[1] * b[0] < 0: pts = [pts[k] for k in (1, 0, 3, 2)]
        quad(im, tex, pts, light); up = abs(nrm[0]) < 1e-6 and nrm[1] < 0
        if up or not top: ImageDraw.Draw(mask).polygon(pts, fill=255)
    return im, mask
def tops():                                                # the sides look the same after every quarter turn, the upper side only after a whole one: it has pictures of its own, laid over the cube's
    tex = head().filter(ImageFilter.GaussianBlur(1)); ims = [cube(i, tex, 1) for i in range(TURNS * 4)]; bx = [m.getbbox() for _, m in ims]; a, b = min(x[1] for x in bx) // S, -(-max(x[3] for x in bx) // S); assert (a, b) == (TOP_Y, TOP_Y + TOP_H), (a, b)
    group([(im.crop((0, a * S, CUBE * S, b * S)), m.crop((0, a * S, CUBE * S, b * S))) for im, m in ims], 'top', (CUBE, TOP_H))
def glyph(t, size):                                        # a silver letter
    f = ImageFont.truetype(N + 'Sans-Black.ttf', size); bx = f.getbbox(t); m = Image.new('L', (size, size)); ImageDraw.Draw(m).text(((size - bx[2] - bx[0]) / 2, (size - bx[3] - bx[1]) / 2), t, 255, f); y = np.linspace(0, 1, size)[:, None] * np.ones((1, size))
    v = np.where(y < .5, 250 - 150 * np.abs(y - .25), 118 + 230 * (y - .5)); inner = np.asarray(m.filter(ImageFilter.MinFilter(9))) > 128; v = np.where(inner, v, np.where(y < .5, 255, 190)); return Image.fromarray(np.dstack([np.clip(v, 0, 255), np.clip(v, 0, 255), np.clip(v * 1.04 + 4, 0, 255), np.asarray(m)]).astype('uint8'))
def letter(g, i):                                          # one full tumble in SPINS pictures; 0: upright. Its thickness: the same letter further back, dark
    n = LET * S; im = Image.new('RGB', (n, n)); mask = Image.new('L', (n, n)); a = 2 * math.pi * i / SPINS; R = rot(a, .35 * math.sin(a), .5 * math.sin(a)); C = np.array([(-1, -1, 0), (1, -1, 0), (1, 1, 0), (-1, 1, 0)], float); order = np.linspace(.16, -.16, 9)
    if (R @ np.array([0, 0, 1.]))[2] < 0: order = order[::-1]
    for j, z in enumerate(order):
        pts = [project(R @ (v + np.array([0, 0, z])), n * 2.75, n) for v in C]; end = j == 8; one = Image.new('RGB', (n, n)); t = g if end else Image.merge('RGBA', [c.point(lambda v: 78) for c in g.split()[:3]] + [g.split()[3]])
        quad(im, t, pts, (.8 + .25 * abs(math.cos(a))) if end else 1); q = Image.new('RGBA', (n, n)); w = g.size[0]
        k = Image.new('RGB', (n, n)); quad(k, Image.merge('RGBA', [Image.new('L', g.size, 255)] * 3 + [g.split()[3]]), pts, 1); mask = Image.fromarray(np.maximum(np.asarray(mask), np.asarray(k)[..., 0]))
    return im, mask
def word():                                                # torn by three claws
    k = S; f = ImageFont.truetype(N + 'Sans-CondensedBlackItalic.ttf', 74 * k); bx = f.getbbox('JAGUAR'); m = Image.new('L', (bx[2] - bx[0], bx[3] - bx[1])); ImageDraw.Draw(m).text((-bx[0], -bx[1]), 'JAGUAR', 255, f); m = m.resize((WW * k - 8, WH * k - 8), Image.LANCZOS); q = Image.new('L', (WW * k, WH * k)); q.paste(m, (4, 4)); d = ImageDraw.Draw(q); rnd = np.random.default_rng(7); w, h = q.size
    for x0 in np.linspace(.06, 1.0, 7):
        for o in (0, .036, .072):
            t = np.linspace(0, 1, 14); wid = (np.sin(t * math.pi) * 5 + 1) * (1 + rnd.random(14) * .7); cx = (x0 + o) * w - t * h * .85 + rnd.random(14) * 5; y = (.12 + rnd.random() * .22) * h + t * h * .62; d.polygon([*zip(cx - wid, y), *reversed(list(zip(cx + wid, y)))], fill=0)
    y = np.linspace(0, 1, h)[:, None] * np.ones((1, w)); e = np.asarray(q.filter(ImageFilter.GaussianBlur(5))).astype(float) / 255; hi = np.clip(e - np.roll(e, 9, 0), 0, 1); im = np.dstack([np.clip(250 - 90 * y + 60 * hi, 0, 255), np.clip(64 - 56 * y + 190 * hi, 0, 255), np.clip(20 - 8 * y + 90 * hi, 0, 255)]).astype('uint8'); return Image.fromarray(im), q
def group(ims, name, size):
    w, h = size; small = [(np.asarray(im.resize(size, Image.BOX)).astype(float), np.asarray(m.resize(size, Image.BOX)).astype(float) / 255) for im, m in ims]; big = Image.fromarray(np.vstack([np.clip(a, 0, 255) for a, _ in small]).astype('uint8')); mk = np.vstack([m for _, m in small])
    q = big.quantize(255, Image.Quantize.MEDIANCUT, dither=0); p = np.array((q.getpalette() + [0] * 768)[:765]).reshape(255, 3); v = p[:, 0] >> 3 << 11 | p[:, 2] >> 3 << 6 | p[:, 1] >> 2; v[v == 0] = 1; d = np.asarray(q).astype(int) + 1; d[mk < .3] = 0
    (B / f'pw_{name}.bin').write_bytes(np.concatenate([[0], v]).astype('>u2').tobytes() + d.astype('uint8').tobytes()); rgb = np.vstack([[[0, 0, 0]], p])[d].astype('uint8'); return [rgb[i * h:(i + 1) * h] for i in range(len(ims))]
def save(name, s):
    s = s / np.abs(s).max() * 30000
    with wave.open(str(P / f'sounds/{name}.wav'), 'w') as w: w.setparams((1, 2, 11025, 0, 'NONE', '')); w.writeframes(s.astype('<i2').tobytes())
def roar():                                                # a rough low voice through a throat that opens and closes, with breath
    sr, T = 11025, 1.75; n = int(sr * T); t = np.arange(n) / sr; rnd = np.random.default_rng(3); smooth = lambda x, k: np.convolve(x, np.hanning(k) / np.hanning(k).sum(), 'same')
    f = np.interp(t, [0, .2, .5, 1.1, T], [70, 128, 112, 84, 52]) * (1 + .45 * smooth(rnd.normal(size=n), 220)); ph = np.cumsum(f) / sr; k = np.floor(ph).astype(int); q = ph - k; beat = (.55 + .45 * rnd.random(k[-1] + 2)) * np.where(np.arange(k[-1] + 2) % 3 == 0, 1, .5)       # each push of the throat has its own strength, every third is strong: a growl
    v = beat[k] * np.exp(-q * 7) * np.where(q < .03, q / .03, 1); v = np.append(0, np.diff(v)) * 5 + v * .8 - .1; x = v + rnd.normal(size=n) * (.03 + .2 * beat[k] * np.exp(-q * 4)); H = 512; win = np.hanning(H + 1)[:H]; out = np.zeros(n + H); fr = np.fft.rfftfreq(H, 1 / sr)
    for i in range(0, n - H, H // 4):
        a = (i + H / 2) / sr; F1 = np.interp(a, [0, .3, .9, T], [320, 760, 640, 300]); F2 = np.interp(a, [0, .3, .9, T], [800, 1500, 1200, 750]); g = np.exp(-((fr - F1) / 210) ** 2) + .55 * np.exp(-((fr - F2) / 330) ** 2) + .16 * np.exp(-((fr - 2700) / 700) ** 2) + .5 * np.exp(-((fr - 130) / 90) ** 2); out[i:i + H] += np.fft.irfft(np.fft.rfft(x[i:i + H] * win) * g) * win
    out = np.tanh(out[:n] / np.std(out[:n]) * .9) * np.interp(t, [0, .06, .22, .95, T - .03, T], [0, .5, 1, .85, .04, 0]); save('roar', out)
def chime():                                               # three notes upwards, then a glitter
    sr, T = 11025, 1.7; n = int(sr * T); t = np.arange(n) / sr; o = np.zeros(n)
    for at, f, a in ((0, 392, 1), (.16, 523.25, 1), (.32, 783.99, 1.1), *((.5 + i * .055, 1567.98 * r, .22 - i * .015) for i, r in enumerate((1, 1.26, 1.5, 2, 1.5, 2, 2.52, 2)))):
        q = t - at; o += np.where(q >= 0, a * np.exp(-np.maximum(q, 0) * (2.6 if a > .5 else 7)) * (np.sin(2 * np.pi * f * q) + .35 * np.sin(4 * np.pi * f * q + 1) + .15 * np.sin(2 * np.pi * f * 1.004 * q)), 0)
    save('chime', o * np.interp(t, [0, .004, T - .25, T], [0, 1, 1, 0]))
if __name__ == '__main__':
    roar(); chime(); tex = head().filter(ImageFilter.GaussianBlur(1)); c = group([cube(i, tex) for i in range(TURNS)], 'cube', (CUBE, CUBE)); tops(); l = group([letter(glyph(t, 256), i) for t in 'ATRI' for i in range(SPINS)], 'let', (LET, LET)); w = group([word()], 'word', (WW, WH))
    (P / 'power_art.h').write_text(f'/* made by tools/mkpower.py */\n#define PW_TURNS {TURNS}\n#define PW_SPINS {SPINS}\n#define PW_CUBE {CUBE}\n#define PW_TOP_Y {TOP_Y}\n#define PW_TOP_H {TOP_H}\n#define PW_LET {LET}\n#define PW_WW {WW}\n#define PW_WH {WH}\nextern const uint8_t pw_cube[], pw_let[], pw_word[];\n')
    (P / 'power_art.s').write_text('; made by tools/mkpower.py\n\t.data\n' + ''.join(f'\t.phrase\n\t.globl _pw_{n}\n\t.globl pw_{n}\n_pw_{n}:\npw_{n}:\n\t.incbin "build/pw_{n}.bin"\n' for n in ('cube', 'let', 'word')))
    sheet = Image.new('RGB', (12 * 98, 98 + 4 * 46 + 66), (0, 0, 0)); [sheet.paste(Image.fromarray(a), (i * 98, 0)) for i, a in enumerate(c)]; [sheet.paste(Image.fromarray(a), (i % 12 * 98, 98 + i // 12 * 46)) for i, a in enumerate(l)]; sheet.paste(Image.fromarray(w[0]), (0, 98 + 184)); sheet.save(B / 'power.png')
