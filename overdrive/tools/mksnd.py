#!/usr/bin/env python3
"""sounds/*.wav (from JagJongg) -> build/*.snd (unsigned 8 bit), sounds.h, sounds.s"""
import struct, wave
from pathlib import Path
P = Path(__file__).resolve().parent.parent; h = ['/* made by tools/mksnd.py: lengths in samples */']; a = ['; made by tools/mksnd.py', '\t.data']
for f in sorted((P / 'sounds').glob('*.wav')):
    n = f.stem
    with wave.open(str(f)) as w: s = struct.unpack(f'<{w.getnframes()}h', w.readframes(w.getnframes()))
    b = bytes(max(0, min(255, (v + 128 >> 8) + 128)) for v in s)
    (P / f'build/{n}.snd').write_bytes(b + b'\x80' * (-len(b) % 4)); h.append(f'#define LEN_{n.upper()} {len(s)}u')
    a += ['\t.phrase', f'\t.globl _snd_{n}', f'\t.globl snd_{n}', f'_snd_{n}:', f'snd_{n}:', f'\t.incbin "build/{n}.snd"']
(P / 'sounds.h').write_text('\n'.join(h) + '\n'); (P / 'sounds.s').write_text('\n'.join(a) + '\n')
