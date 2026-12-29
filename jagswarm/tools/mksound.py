#!/usr/bin/env python3
"""All sounds computed, no recordings: build/NAME.snd (unsigned 8 bit), sounds.h, sounds.s, sounds/*.wav to listen to."""
import math, random, struct, wave
from pathlib import Path
P = Path(__file__).resolve().parent.parent; RATE = 22050
random.seed(3)


def tone(ms, freq, level=lambda k: 1 - k, shape=.5, noise=0):
    """freq(k) in Hz and level(k), k from 0 to 1; shape: part of the square wave that is up; noise: mixed in"""
    n = RATE * ms // 1000; ph = 0; out = []; hold = 0; last = 0
    for i in range(n):
        k = i / n; f = freq(k); ph += f / RATE; hold += f * 8 / RATE
        if hold >= 1: hold %= 1; last = random.uniform(-1, 1)
        s = 1 if ph % 1 < shape else -1
        out.append((s * (1 - noise) + last * noise) * level(k))
    return out


def tune(notes, ms, shape=.5):
    return [v for n, d in notes for v in tone(int(ms * d), lambda k, n=n: 440 * 2 ** ((n - 69) / 12), lambda k: (1 - k) ** .6, shape)]


def finish(s, peak):
    a = 0; o = []
    for v in s: a += (v - a) * .55; o.append(a)               # a little rounder
    m = max(map(abs, o)); n = len(o)
    return [v / m * peak * min(1, (n - 1 - i) / 150) for i, v in enumerate(o)]


S = {'shot': (tone(110, lambda k: 1900 * (1 - k) ** 1.5 + 250, shape=.3), .6),
     'hit': (tone(90, lambda k: 700 - 300 * k, noise=.3), .7),
     'kill': (tone(230, lambda k: 900 * (1 - k) ** 2 + 90, lambda k: (1 - k) ** 1.5, noise=.75), .85),
     'boom': (tone(1200, lambda k: 420 * (1 - k) ** 2 + 30, lambda k: (1 - k) ** 1.2, noise=.9), .95),
     'beam': (tone(300, lambda k: 330 + 130 * math.sin(k * 6.2832 * 3), lambda k: .8, .25), .5),
     'taken': (tune([(76, 1), (72, 1), (69, 1), (64, 1), (60, 1), (57, 3)], 110, .3), .7),
     'free': (tune([(67, 1), (72, 1), (76, 1), (79, 1)], 60), .7),
     'double': (tune([(72, 1), (76, 1), (79, 1), (84, 2), (79, 1), (84, 3)], 75), .7),
     'dive': (tone(480, lambda k: 1200 - 800 * k + 60 * math.sin(k * 70), lambda k: (1 - k) ** .5, .4), .5),
     'wave': (tune([(60, 1), (64, 1), (67, 1), (72, 2), (67, 1), (72, 1), (76, 3)], 95, .35), .7),
     'life': (tune([(76, 1), (79, 1), (84, 1), (79, 1), (84, 1), (88, 2)], 70), .7),
     'prize': (tune([(67, 1), (69, 1), (72, 1), (76, 2), (72, 1), (76, 1), (79, 4)], 100, .35), .7),
     'perfect': (tune([(72, 1), (72, 1), (72, 1), (79, 3), (76, 1), (79, 1), (84, 2), (79, 1), (84, 1), (88, 6)], 105, .35), .75),
     'power': (tune([(64, 1), (69, 1), (76, 1), (81, 3)], 55, .3), .7),
     'shield': (tone(420, lambda k: 1500 - 1100 * k + 200 * math.sin(k * 90), lambda k: 1 - k, .5, .15), .7),
     'alarm': (tone(1500, lambda k: 380 + 240 * (k * 4 % 1), lambda k: .8 if k * 4 % 1 < .85 else 0, .4), .6),
     'over': (tune([(67, 2), (64, 2), (60, 2), (59, 1), (57, 1), (55, 4)], 120, .35), .7)}
(P / 'sounds').mkdir(exist_ok=True)
h, a = ['/* made by tools/mksound.py: lengths in samples */'], ['; made by tools/mksound.py', '\t.data']
for n, (s, peak) in S.items():
    v = [int(x * 32000) for x in finish(s, peak)]
    with wave.open(str(P / f'sounds/{n}.wav'), 'wb') as w:
        w.setparams((1, 2, RATE, 0, 'NONE', '')); w.writeframes(struct.pack(f'<{len(v)}h', *v))
    b = bytes(max(0, min(255, (x + 128 >> 8) + 128)) for x in v)
    (P / f'build/{n}.snd').write_bytes(b + bytes([128]) * (-len(b) % 4))
    h.append(f'#define LEN_{n.upper()} {len(v)}')
    a += ['\t.phrase', f'\t.globl _snd_{n}', f'\t.globl snd_{n}', f'_snd_{n}:', f'snd_{n}:', f'\t.incbin "build/{n}.snd"']
(P / 'sounds.h').write_text('\n'.join(h) + '\n'); (P / 'sounds.s').write_text('\n'.join(a) + '\n')
