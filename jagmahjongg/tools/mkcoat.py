#!/usr/bin/env python3
"""coat.h: rosettes of a jaguar's coat, 8 of 24 x 24 in 2 bits per pixel (0 nothing, 1 black, 2 the inside); our own drawing."""
import math, random
from pathlib import Path
rnd = random.Random(11)
out = []
for s in range(8):
    small = s >= 6                                       # two plain spots
    ph = [rnd.uniform(0, 6.28) for _ in range(4)]
    gaps, a = [], rnd.uniform(0, 6.28)
    for _ in range(rnd.choice((3, 4, 4))):
        gaps.append(a); a += rnd.uniform(1.2, 2.2)
    sx, sy = rnd.uniform(.85, 1.1), rnd.uniform(.8, 1)
    rows = []
    for y in range(24):
        row = []
        for x in range(24):
            dx, dy = (x - 11.5) / sx, (y - 11.5) / sy
            r, t = math.hypot(dx, dy), math.atan2(dy, dx)
            edge = (4 if small else 10.2) + 1.0 * math.sin(2 * t + ph[0]) + .7 * math.sin(3 * t + ph[1])
            near = min(abs(math.remainder(t - g, 2 * math.pi)) for g in gaps)
            thick = min(4.6, 7.5 * (near - .16)) + .7 * math.sin(5 * t + ph[2])
            if small: v = r < edge
            elif near > .16 and edge - thick < r < edge - (max(0, .45 - near) * 3): v = 1
            elif r < edge - 2.5: v = 2
            else: v = 0
            if not small and s % 2 and math.hypot(dx - 1.5 * math.cos(ph[3]), dy - 1.5 * math.sin(ph[3])) < 1.7: v = 1
            row.append(int(v))
        rows.append(row)
    out.append(rows)
text = '/* made by tools/mkcoat.py */\nstatic const uint32_t coat[8][24][2] = {\n'
for rows in out:
    text += '    {' + ', '.join('{ 0x%08Xu, 0x%08Xu }' % tuple(sum(v << (30 - 2 * i) for i, v in enumerate(r[k:k + 12])) for k in (0, 12)) for r in rows) + '},\n'
(Path(__file__).resolve().parent.parent / 'coat.h').write_text(text + '};\n')
