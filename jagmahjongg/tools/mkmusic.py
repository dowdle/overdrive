#!/usr/bin/env python3
"""Compose the background music: art/music.mod (ProTracker, 4 channels, any MOD player opens it).
C pentatonic (C D E G A) like the little tunes in main.c, so the effects always fit. Instruments are computed, no
recordings. Channels: 1 zither melody, 2 flute, 3 broken chords, 4 bass. One cell = an eighth, 75 beats per minute.
In the melodies a letter is a note, "." goes on sounding, "-" lets the flute fade."""
import math, random, struct
from pathlib import Path
P = Path(__file__).resolve().parent.parent
random.seed(75)
PAULA = 7093789.2 / 2
RATE2, RATE3 = PAULA / 428, PAULA / 214                  # sampling rates of the MOD notes C-2 and C-3
N = {'C': 0, 'D': 2, 'E': 4, 'G': 7, 'A': 9}

SONG = {  # name: (chords, melody, flute), four bars of eight eighths each
    'A': ('C A G C', 'E5 . G5 A5 . G5 E5 . | E5 . D5 . C5 . . . | D5 . E5 G5 . E5 D5 . | C5 . . . . . . .',
          '. . . . . . . . | . . . . . . . . | . . . . . . . . | . . G4 . A4 . C5 -'),
    'A2': ('A D G C', 'A5 . G5 E5 . G5 A5 . | A5 . G5 . E5 . D5 . | D5 . E5 G5 E5 . D5 . | C5 . . . . . G4 .',
           '. . . . . . . . | . . . . . . . . | . . . . . . . . | . . E5 . . D5 C5 -'),
    'B': ('A C D G', '. . . . . . . . | . . . . G5 A5 . . | . . . . . . . . | . . . . D5 E5 G5 A5',
          'A4 . . C5 . . D5 . | E5 . . . . - . . | D5 . . E5 . . A4 . | G4 . . . . - . .'),
    'C': ('A G D A', 'C5 . A4 . G4 . A4 . | D5 . . . . . . . | E5 . D5 . C5 . D5 . | A4 . . . . . . .',
          '. . . . . . . . | . . G4 . . . E4 - | . . . . . . . . | . . E5 . . . G5 -'),
    'R': ('C A C G', 'G5 . . . . . . . | E5 . . . . . . . | C5 . . . . . D5 . | D5 . . . . . . .',
          '. . . . . . . . | . . . . . . . . | . . . . . . . . | . . . . . . . .')}
ORDER = 'A A2 B C A B A2 R'.split()
CHORDS = {'C': ('C3', '. G3 C4 E4 G4 E4 C4 G3'), 'A': ('A2', '. E3 A3 C4 E4 C4 A3 E3'),
          'G': ('G2', '. D3 G3 A3 D4 A3 G3 D3'), 'D': ('D3', '. A3 D4 E4 A4 E4 D4 A3')}
SPEED = 10                                               # ticks (of 1/50 s) per row, two rows are an eighth


def string(freq, rate, seconds, damp, soft):
    """Karplus-Strong string: a loop as long as one period, a little duller at each turn."""
    n, d = int(rate * seconds), rate / freq - .5
    k, frac = int(d), d - int(d)
    s = [random.uniform(-1, 1) for _ in range(k + 2)]
    for _ in range(soft):
        s = [(a + b) / 2 for a, b in zip(s, s[1:] + s[:1])]
    mean = sum(s) / len(s)
    s = [v - mean for v in s]
    for i in range(k + 2, n):
        x = lambda j: s[j - k] * (1 - frac) + s[j - k - 1] * frac
        s.append((x(i) + x(i - 1)) / 2 * damp)
    return level([v * min(1, i / 6) * min(1, (n - i) / (n * .3)) for i, v in enumerate(s)])


def level(s):
    m = max(map(abs, s))
    s = [int(round(v / m * 120)) for v in s]
    s = s[:len(s) & ~1]
    s[0] = s[1] = 0
    return s


def flute(freq, rate):
    cycles = 64
    loop = round(cycles * rate / freq / 2) * 2
    w = 2 * math.pi * cycles / loop
    start = round(.09 * rate / (loop / cycles)) * loop // cycles & ~1
    air = [random.uniform(-1, 1) for _ in range(loop)]
    s = []
    for i in range(start + loop):
        j = (i - start) % loop
        a = w * j
        t = math.sin(a) + .22 * math.sin(2 * a + .4) + .10 * math.sin(3 * a) + .05 * (air[j] + air[j - 1])
        s.append(t * min(1, i / max(1, start)))
    return level(s), start, loop


def midi(n): return 12 * (int(n[1]) + 1) + N[n[0]]


def period(semi):                                        # semitones above C-1
    assert 0 <= semi < 36, semi
    return round(856 / 2 ** (semi / 12))


zither = string(523.25, RATE3, 1.5, .997, 1)             # C-3 = C5: covers C3 to B5
low = string(130.81, RATE2, 2.0, .996, 2)                # C-2 = C3: covers C2 to B4
fl, fl_start, fl_loop = flute(523.25, RATE3)
INST = [('zither', zither, 44, 0, 2), ('low zither', low, 40, 0, 2), ('flute', fl, 20, fl_start, fl_loop)]
BASE = {1: midi('C3'), 2: midi('C2'), 3: midi('C3')}


def cell(note=None, inst=0, eff=0, par=0):
    p = period(midi(note) - BASE[inst]) if note else 0
    return bytes(((inst & 16) | p >> 8, p & 255, (inst & 15) << 4 | eff, par))


def pattern(name):
    chords, mel, flu = SONG[name]
    mel, flu = (s.replace('|', ' ').split() for s in (mel, flu))
    assert len(mel) == len(flu) == 32, name
    out, held = [], 0
    for e in range(32):
        bass, arp = CHORDS[chords.split()[e // 8]]
        a = arp.split()[e % 8]
        c1 = cell(mel[e], 1, 12, 44 if e % 4 == 0 else 34) if mel[e] != '.' else cell()
        if flu[e] == '-':
            c2, held = cell(eff=10, par=4), 0
        elif flu[e] != '.':
            c2, held = cell(flu[e], 3), 1
        else:
            c2 = cell(eff=4, par=0x42) if held else cell()
        c3 = cell(a, 2, 12, 15 if e % 2 else 19) if a != '.' else cell(eff=15, par=SPEED)
        c4 = cell(bass, 2, 12, 34) if e % 8 == 0 else cell()
        out.append(c1 + c2 + c3 + c4)
        out.append(cell() + (cell(eff=10, par=4) if flu[e] == '-' else cell(eff=4, par=0x42) if held else cell()) + cell() * 2)
    return b''.join(out)


def mod(path, title, inst, order, patterns):
    b = title.ljust(20, b'\0')
    for i in range(31):
        if i < len(inst):
            n, s, v, ls, ll = inst[i]
            b += n.encode().ljust(22, b'\0') + struct.pack('>HBBHH', len(s) // 2, 0, v, ls // 2, max(1, ll // 2))
        else:
            b += bytes(22) + struct.pack('>HBBHH', 0, 0, 0, 0, 1)
    b += bytes((len(order), 0)) + bytes(order).ljust(128, b'\0') + b'M.K.' + b''.join(patterns)
    for _, s, *_ in inst:
        b += struct.pack(f'{len(s)}b', *s)
    (P / path).write_bytes(b)
    print(path, len(b), 'bytes')


names = list(SONG)
mod('art/music.mod', b'JagJongg', INST, [names.index(o) for o in ORDER], [pattern(n) for n in names])


# ---- the fanfare for a won game: three brass voices, kettledrum and cymbal; 80 ms per row, played once
def brass(freq, rate):
    cycles = 32
    loop = round(cycles * rate / freq / 2) * 2
    start = loop
    s = []
    for i in range(start + loop):
        a = 2 * math.pi * cycles * i / loop
        t = min(1, i / (.07 * rate))                     # the higher tones come in a little later
        s.append(min(1, i / (.012 * rate)) * sum(math.sin(k * a + .3 * k) * (.80 ** k) * t ** ((k - 1) / 3)
                                                 for k in range(1, 7)))
    return level(s), start, loop


def drum(freq, rate, seconds):
    n = int(rate * seconds)
    return level([(math.sin(6.2832 * freq * i / rate * (1 + .15 * math.exp(-i / 300))) +
                   .4 * math.sin(6.2832 * freq * 1.5 * i / rate) * math.exp(-i / 1200) +
                   .5 * random.uniform(-1, 1) * math.exp(-i / 90)) * math.exp(-4 * i / n) * (1 - i / n) for i in range(n)])


def cymbal(rate, seconds):
    n = int(rate * seconds)
    r = [random.uniform(-1, 1) for _ in range(n + 1)]
    return level([(r[i + 1] - r[i]) * math.exp(-4 * i / n) * (1 - i / n) for i in range(n)])


br, br_start, br_loop = brass(1046.5, RATE3)
F_INST = [('brass', br, 52, br_start, br_loop), ('kettledrum', drum(130.81, RATE2, .9), 60, 0, 2),
          ('cymbal', cymbal(RATE3, 1.1), 44, 0, 2)]
N.update(F=5, B=11)
BASE = {1: midi('C4'), 2: midi('C2'), 3: midi('C3')}
FAN = (  # first voice, second voice, third voice, drums (K = kettledrum on C, k = on G, X = cymbal); 64 rows
    'G4 . G4 G4 C5 . . . G4 . C5 . E5 . . . C5 . E5 . G5 . . . . . - . G5 . G5 . '
    'A5 . . . F5 . A5 . G5 . . . E5 . G5 . F5 . E5 . D5 . G5 . C6 . . . . . . . . . . . . . - .',
    'E4 . E4 E4 G4 . . . E4 . G4 . C5 . . . G4 . C5 . E5 . . . . . - . E5 . E5 . '
    'F5 . . . C5 . F5 . E5 . . . C5 . E5 . D5 . C5 . B4 . D5 . E5 . . . . . . . . . . . . . - .',
    'C4 . C4 C4 E4 . . . C4 . E4 . G4 . . . E4 . G4 . C5 . . . . . - . C5 . C5 . '
    'C5 . . . A4 . C5 . C5 . . . G4 . C5 . A4 . G4 . G4 . B4 . G4 . . . . . . . . . . . . . - .',
    '. . . . K . . . k . . . K . . . K . k . X . k k K . . . k . k . '
    'K . . . k . . . K . . . k . . . K . k . K . k k X . K . k . K . . . . . . .')


def fan_rows():
    v = [f.split() for f in FAN]
    n = len(v[0])
    v[3] += ['.'] * (n - len(v[3]))
    assert all(len(c) == n for c in v), [len(c) for c in v]
    rows = []
    for r in range(n):
        row = b''
        for c in range(3):
            t = v[c][r]
            row += cell() if t == '.' else cell(eff=10, par=5) if t == '-' else cell(t, 1, 12, (54, 38, 38)[c])
        d = v[3][r]
        row += {'.': cell(), 'K': cell('C3', 2), 'k': cell('G2', 2), 'X': cell('C5', 3)}[d]
        rows.append(row)
    rows[-1] = cell(eff=10, par=5) * 3 + cell()
    while len(rows) % 64:
        rows.append(cell(eff=10, par=5) * 3 + cell())
    rows[0] = rows[0][:12] + cell(eff=15, par=4)         # the speed; no drum on the first row
    return b''.join(rows)


fr = fan_rows()
mod('art/fanfare.mod', b'You won', F_INST, range(len(fr) // 1024), [fr])


# ---- three more tunes for the background, the same instruments and scale; made last, so that the ones above stay as they are
def tune(path, title, song, order, chords, speed, vol):
    global SONG, CHORDS, SPEED, BASE
    SONG, CHORDS, SPEED = song, chords, speed
    BASE = {1: midi('C3'), 2: midi('C2'), 3: midi('C3')}
    names = list(song)
    inst = [(n, s, v, a, b) for (n, s, _, a, b), v in zip(INST, vol)]
    order = order.split()
    mod(path, title, inst, [names.index(o) for o in order], [pattern(n) for n in names])
    print('  ', len(order) * 64 * speed / 50, 'seconds')


tune('art/river.mod', b'Evening River', {                # slow, the flute sings, the zither answers
    'A': ('C G A G', '. . . . . . . . | . . . . . . E5 G5 | A5 . . . . . . . | . . G5 E5 D5 . C5 .',
          'E4 . . . G4 . A4 . | D5 . . . C5 . A4 - | C5 . . . A4 . G4 . | E4 . . . . - . .'),
    'B': ('A C D G', '. . . . . . E5 . | G5 . . . . . . . | . . . . A5 . G5 . | E5 . D5 . . . . .',
          'A4 . . . C5 . D5 . | E5 . . . G5 . E5 - | D5 . . . E5 . D5 . | G4 . . . . . . -'),
    'C': ('A G D C', 'C5 . . E5 . . D5 . | G4 . . . . . A4 . | D5 . . E5 . . G5 . | E5 . . . . . . .',
          '. . . . . . . . | . . D4 . E4 . G4 - | . . . . . . . . | . . C5 . . A4 G4 -'),
    'D': ('D A G C', 'A5 . . . G5 . . . | E5 . . . . . D5 . | D5 . . . E5 . . . | C5 . . . . . . .',
          'D4 . . . . . E4 . | A4 . . . . . - . | G4 . . . . . A4 . | C5 . . . . . . -')},
     'A B C A D C B D', {'C': ('C3', '. . E3 G3 C4 . G3 .'), 'G': ('G2', '. . D3 G3 A3 . G3 .'),
                         'A': ('A2', '. . E3 A3 C4 . A3 .'), 'D': ('D3', '. . A3 D4 E4 . D4 .')}, 13, (36, 36, 13))

tune('art/market.mod', b'Market Day', {                  # quick, the zither runs
    'A': ('C A G C', 'C5 . E5 G5 A5 G5 E5 . | A5 . G5 E5 D5 E5 C5 . | D5 . D5 E5 G5 E5 D5 . | C5 D5 E5 . C5 . . .',
          '. . . . . . . . | . . . . . . . . | . . . . . . . . | . . . . . . G4 -'),
    'A2': ('C A D G', 'C5 . E5 G5 A5 G5 E5 . | A5 . G5 A5 G5 E5 D5 . | A4 C5 D5 . E5 D5 C5 . | D5 . E5 D5 G4 . . .',
           '. . . . . . . . | . . . . . . . . | . . . . . . . . | . . . . G4 . A4 -'),
    'B': ('A A D D', 'E5 . . . E5 . D5 . | C5 . . . A4 . . . | D5 . . . D5 . E5 . | A4 . . . . . . .',
          'A4 . C5 . E5 . . . | . . E5 . D5 . C5 - | D5 . E5 . G5 . . . | . . E5 . D5 . . -'),
    'C': ('G C G C', 'G5 E5 D5 E5 G5 . G5 . | E5 D5 C5 D5 E5 . . . | D5 E5 G5 A5 G5 E5 D5 . | C5 . G4 . C5 . . .',
          '. . . . . . . . | . . . . . . G4 - | . . . . . . . . | . . . . E5 . C5 -'),
    'R': ('C G A G', 'G5 . . . E5 . . . | D5 . . . . . . . | C5 . . . E5 . . . | D5 . . . . . . .',
          '. . . . . . . . | . . G4 . . . A4 - | . . . . . . . . | . . G4 . . . . -')},
     'A A2 B A C C B A2 R A B C', {'C': ('C3', '. G3 E4 G3 C4 G3 E4 G3'), 'G': ('G2', '. D3 A3 D3 G3 D3 A3 D3'),
                                   'A': ('A2', '. E3 C4 E3 A3 E3 C4 E3'), 'D': ('D3', '. A3 E4 A3 D4 A3 E4 A3')}, 7, (42, 32, 22))

tune('art/moon.mod', b'Moon Garden', {                   # very quiet, single tones with much air between them
    'A': ('A A D D', 'A4 . . . . . C5 . | E5 . . . . . . . | D5 . . . . . C5 . | A4 . . . . . . .',
          '. . . . . . . . | . . . . A4 . G4 - | . . . . . . . . | . . D4 . . . E4 -'),
    'B': ('G G A A', 'G4 . . A4 . . D5 . | . . . . . . . . | C5 . . D5 . . A4 . | . . . . . . . .',
          '. . . . . . . . | . . B4 . . . G4 - | . . . . . . . . | . . E5 . . . C5 -'.replace('B4', 'A4')),
    'C': ('D A G A', '. . . . . . . . | . . . . G5 . E5 . | . . . . . . . . | . . . . E5 . A5 .',
          'A4 . . . . . D5 . | C5 . . . . . - . | D5 . . . . . G4 . | A4 . . . . . . -'),
    'D': ('C G D A', 'E5 . . . G5 . . . | D5 . . . . . . . | A4 . . . D5 . . . | C5 . . . A4 . . .',
          '. . . . . . . . | . . D5 . . . G4 - | . . . . . . . . | . . . . . . . .')},
     'A B C A D B C', {'C': ('C3', '. . . G3 . . E4 .'), 'G': ('G2', '. . . D3 . . A3 .'),
                       'A': ('A2', '. . . E3 . . C4 .'), 'D': ('D3', '. . . A3 . . E4 .')}, 14, (44, 42, 22))
