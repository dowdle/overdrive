#!/usr/bin/env python3
"""Composes the menu's tune: build/song.mod, ProTracker, 4 channels: bells, an echo of them, soft chords, bass. An own tune in D, slow, in 3/4.
Melody: six eighths a bar, "." sounds on."""
import math, struct
from pathlib import Path
P = Path(__file__).resolve().parent.parent; RATE = 7093789.2 / 2 / 214
N = dict(zip('C c D d E F f G g A a B'.split(), range(12)))
CH = {'D': 'D f A', 'G': 'G B D', 'A': 'A c E', 'Bm': 'B D f', 'Em': 'E G B', 'fm': 'f A c'}
SONG = {'A': ('D Bm G A D fm G A', 'A4 . . D5 . . | f5 . E5 D5 . . | B4 . . D5 . . | c5 . B4 A4 . . | A4 . . D5 . . | f5 . A5 f5 . . | E5 . D5 B4 . . | c5 . . . . .'),
        'A2': ('D Bm G A Bm G A D', 'A4 . . D5 . . | f5 . E5 D5 . . | B4 . . D5 . . | c5 . B4 A4 . . | D5 . . B4 . . | G4 . B4 D5 . . | E5 . D5 c5 . . | D5 . . . . .'),
        'B': ('G D Em Bm G D Em A', 'G5 . . f5 . E5 | f5 . . D5 . . | E5 . . G5 . E5 | D5 . . . . . | G5 . . f5 . E5 | f5 . . A5 . . | G5 . E5 B4 . D5 | c5 . . . . .')}
ORDER = 'A A2 B A2'.split()
def level(s, pk=118):
    m = max(map(abs, s)); s = [int(round(v / m * pk)) for v in s]; s = s[:len(s) & ~1]; s[0] = s[1] = 0; return s
def bell(f, sec, tones):
    n = int(RATE * sec); return level([min(1, i / 25) * min(1, (n - i) / (n * .2)) * sum(a * math.sin(6.28318 * f * r * i / RATE) * math.exp(-d * i / n) for r, a, d in tones) for i in range(n)])
INST = [('bells', bell(1046.5, .85, ((1, 1, 4), (2.0, .4, 6), (3.01, .22, 9), (.5, .25, 3))), 34), ('strings', bell(523.25, 1.0, ((1, 1, 1.6), (2, .3, 2.4), (3, .12, 3))), 15), ('bass', bell(130.81, .8, ((1, 1, 2), (2, .45, 3), (3, .2, 4))), 38)]
def midi(n): return 12 * (int(n[1]) + 1) + N[n[0]]
def cell(note=None, inst=0, eff=0, par=0):
    p = 0
    if note is not None: assert 0 <= note < 36, (note, inst); p = round(856 / 2 ** (note / 12))
    return bytes((p >> 8, p & 255, inst << 4 | eff, par))
def pattern(k):                                              # 8 bars of 6 rows, then a break to the next pattern
    chords, mel = SONG[k]; mel = mel.replace('|', ' ').split(); assert len(mel) == 48, (k, len(mel)); out = []
    for r in range(64):
        if r > 47: out.append(bytes(16)); continue
        c = [N[x] for x in CH[chords.split()[r // 6]].split()]; s = r % 6; m = mel[r]; e = mel[r - 2] if r > 1 else '.'
        c1 = cell(midi(m) - 60, 1) if m != '.' else cell(); c2 = cell(midi(e) - 60, 1, 12, 9) if e != '.' else cell()
        ch = [60 + c[0]] + [60 + x + (12 if x < c[0] else 0) for x in c[1:]]
        while ch[0] > 66: ch = [x - 12 for x in ch]
        c3 = cell(ch[(0, 0, 1, 1, 2, 2)[s]] - 48, 2) if s % 2 == 0 else cell()
        c4 = cell(24 + c[0] + 12 * (c[0] < 4) - 24, 3) if s == 0 else cell(24 + c[2] + 12 * (c[2] < 4) - 24, 3, 12, 18) if s == 4 else cell()
        if r == 0: c4 = c4                                   # the speed stands in the echo's channel, which rests there
        if r == 0: c2 = cell(eff=15, par=11)
        if r == 47: c2 = cell(eff=13, par=0)
        out.append(c1 + c2 + c3 + c4)
    return b''.join(out)
names = list(SONG); b = b'Winter 2026'.ljust(20, b'\0')
for i in range(31):
    if i < len(INST): n, s, v = INST[i]; b += n.encode().ljust(22, b'\0') + struct.pack('>HBBHH', len(s) // 2, 0, v, 0, 1)
    else: b += bytes(22) + struct.pack('>HBBHH', 0, 0, 0, 0, 1)
b += bytes((len(ORDER), 0)) + bytes(names.index(o) for o in ORDER).ljust(128, b'\0') + b'M.K.' + b''.join(map(pattern, names))
for _, s, _ in INST: b += struct.pack(f'{len(s)}b', *s)
(P / 'build/song.mod').write_bytes(b)
