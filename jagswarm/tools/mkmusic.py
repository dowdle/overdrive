#!/usr/bin/env python3
"""Composes the music of the game: build/music.mod (ProTracker, 4 channels, any MOD player opens it). An own tune in A minor,
125 beats a minute; the instruments are computed. Channels: 1 melody, 2 broken chords, 3 bass, 4 drums. A bar has 16 rows.
Melody: 8 eighths a bar, "." goes on sounding, "-" is silence."""
import math, random, struct
from pathlib import Path
P = Path(__file__).resolve().parent.parent
random.seed(5)
RATE = 7093789.2 / 2 / 214                               # sampling rate of the MOD note C-3
N = dict(zip('C c D d E F f G g A a B'.split(), range(12)))   # small letter = sharp

CHORDS = {'Am': 'A C E', 'F': 'F A C', 'C': 'C E G', 'G': 'G B D', 'Dm': 'D F A', 'E': 'E g B', 'Em': 'E G B'}
SONG = {  # name: chords of the four bars, melody, drums
    'I': ('Am Am F G', '- . . . . . . . | . . . . . . . . | . . . . . . . . | . . . . . . . .', 'light'),
    'A': ('Am F C G', 'A4 . . E4 A4 . B4 . | C5 . . A4 F4 . . . | G4 . . E4 G4 . C5 . | B4 . . G4 D5 . B4 .', 'full'),
    'A2': ('Am F Dm E', 'A4 . . E4 A4 . B4 . | C5 . . D5 C5 . A4 . | D5 . . C5 A4 . F4 . | E4 . g4 . B4 . . -', 'full'),
    'B': ('Dm Am G C', 'F5 . E5 . D5 . . . | E5 . D5 . C5 . . . | D5 . . B4 G4 . B4 . | C5 . . . G4 . . -', 'full'),
    'B2': ('Dm Am F E', 'F5 . E5 . D5 . A4 . | E5 . C5 . A4 . . . | F4 . A4 . C5 . F5 . | E5 . . . B4 . g4 -', 'full'),
    'C': ('F G Em Am', '. . . . . . . . | . . . . D5 . . . | B4 . . . . . . . | A4 . . . . . . -', 'light')}
ORDER = 'I A A2 B B2 C A A2'.split()
DRUMS = {'light': 'k...h...k...h...', 'full': 'k.h.s.h.k.k.s.h.'}


def level(s, peak=120):
    m = max(map(abs, s)); s = [int(round(v / m * peak)) for v in s]; s = s[:len(s) & ~1]; s[0] = s[1] = 0
    return s


def wave(freq, seconds, tones, fade):
    """tones: strength of each harmonic; the higher ones die sooner"""
    n = int(RATE * seconds); w = 2 * math.pi * freq / RATE
    return level([min(1, i / 40) * min(1, (n - i) / (n * .2)) * sum(a * math.sin(k * w * i) * math.exp(-fade * (1 + k * .5) * i / n)
                  for k, a in enumerate(tones, 1) if k * freq < RATE * .45) for i in range(n)])


def held(freq, tones):
    cycles = 32; loop = round(cycles * RATE / freq / 2) * 2; w = 2 * math.pi * cycles / loop
    s = [min(1, i / 120) * sum(a * math.sin(k * w * i) for k, a in enumerate(tones, 1)) for i in range(2 * loop)]
    return level(s), loop, loop


def pulse(width, n): return [math.sin(math.pi * k * width) / k * .93 ** k for k in range(1, n + 1)]


def drum(kind):
    n = int(RATE * {'k': .16, 's': .16, 'h': .05}[kind]); out = []; ph = last = 0
    for i in range(n):
        k = i / n; ph += (50 + 130 * math.exp(-k * 9)) / RATE; r = random.uniform(-1, 1)
        out.append((1 - k) ** 2 * {'k': math.sin(6.2832 * ph) * 1.0, 's': .6 * r + .5 * math.sin(6.2832 * 190 * i / RATE) * (1 - k) ** 3, 'h': (r - last) * .5}[kind]); last = r
    return level(out)


lead, ls, ll = held(523.25, pulse(.5, 9))
INST = [('melody', lead, 30, ls, ll), ('chords', wave(523.25, .22, pulse(.25, 12), 1.6), 20, 0, 2),
        ('bass', wave(130.81, .30, pulse(.4, 14), 1.2), 30, 0, 2),
        ('kick', drum('k'), 56, 0, 2), ('snare', drum('s'), 34, 0, 2), ('hat', drum('h'), 14, 0, 2)]
BASE = {1: 48, 2: 48, 3: 24}                             # the note that is C-1 for this instrument
def midi(n): return 12 * (int(n[1]) + 1) + N[n[0]]


def cell(note=None, inst=0, eff=0, par=0):
    """note: semitones above C-1"""
    p = 0
    if note is not None:
        assert 0 <= note < 36, (note, inst); p = round(856 / 2 ** (note / 12))
    return bytes((p >> 8, p & 255, inst << 4 | eff, par))


def pattern(name):
    chords, mel, drums = SONG[name]; mel = mel.replace('|', ' ').split(); assert len(mel) == 32, name
    out = []; on = False
    for r in range(64):
        ch = [N[c] for c in CHORDS[chords.split()[r // 16]].split()]; s = r % 16
        m = mel[r // 2] if r % 2 == 0 else '.'
        if m == '-': c1 = cell(eff=12, par=0); on = False
        elif m != '.': c1 = cell(midi(m) - BASE[1], 1, 12, 30); on = True
        else: c1 = cell(eff=4, par=0x53) if on else cell()
        root = ch[0]; up = [60 + root % 12] + [60 + c + (12 if c < root else 0) for c in ch[1:]]
        while up[0] > 65: up = [v - 12 for v in up]
        note = (up + [up[0] + 12])[[0, 1, 2, 3, 2, 1, 2, 3][s % 8]]
        c2 = cell(note - BASE[2], 2, 12, 20 if s % 4 == 0 else 13)
        low = 24 + root + (12 if root < 4 else 0)
        c3 = cell(low + (12 if s in (6, 14) else 0) - BASE[3], 3) if s in (0, 2, 4, 6, 8, 10, 12, 14) else cell()
        d = DRUMS[drums][s]
        if drums == 'full' and r >= 60: d = 's'
        c4 = cell(24, {'k': 4, 's': 5, 'h': 6}[d]) if d != '.' else cell()
        out.append(c1 + c2 + c3 + c4)
    return b''.join(out)


names = list(SONG); b = b'JagSwarm'.ljust(20, b'\0')
for i in range(31):
    if i < len(INST):
        n, s, v, start, loop = INST[i]
        b += n.encode().ljust(22, b'\0') + struct.pack('>HBBHH', len(s) // 2, 0, v, start // 2, max(1, loop // 2))
    else:
        b += bytes(22) + struct.pack('>HBBHH', 0, 0, 0, 0, 1)
b += bytes((len(ORDER), 0)) + bytes(names.index(o) for o in ORDER).ljust(128, b'\0') + b'M.K.' + b''.join(map(pattern, names))
for _, s, *_ in INST: b += struct.pack(f'{len(s)}b', *s)
(P / 'build/music.mod').write_bytes(b)
