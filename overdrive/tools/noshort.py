#!/usr/bin/env python3
"""tools/noshort.py GDBIOS_DIR IMAGE 0|1|2: the card without short names (no_short in files.h; 1: as FatFs leaves them out, 2: as on exFAT): the same games, the list, a folder, a manual or label must come out as with 0. Prints what was found."""
import sys, hashlib
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; how = int(sys.argv[3]); sys.argv[3] = 'swarm'; tag = f'ns{how}{Path(sys.argv[2]).stem}'
src = (P_ / 'tools/mistertest.py').read_text(); src = src[:src.index('start = (P /')].replace("card_{what}", "card_" + tag).replace("Path(__file__).resolve().parent.parent", "P_"); exec(src)
def shot(x): do(f'shot {P_}/build/shots/{tag}_{x}.png')
def text(a, k): return mem(a, k).split(b'\0')[0].decode('latin1')
while num(M['mode']) != 1:
    put(M['no_short'], how.to_bytes(4, 'big')); run(1); assert n < 3000, 'no menu'
run(20); N = num(M['carts_n']); c = [(text(0x158000 + i * 62 + 4, 42), text(0x158000 + i * 62 + 46, 13)) for i in range(N)]
print(N, 'games', hashlib.md5(repr([x[0] for x in c]).encode()).hexdigest()[:8], c[:3], 'pics', num(M['pics_n']) if 'pics_n' in M else '')
key('option', 60); assert num(M['mode']) == 2; print('list', num(M['lines_n'])); shot('list')
for i in range(num(M['lines_n'])):
    if mem(0x190000 + i * 60 + 4, 1)[0]: key('b', 60); print('folder', num(M['lines_n'])); shot('folder'); key('a', 40); break
    key('down', 10)
key('a', 60); assert num(M['mode']) == 1
for i in range(N + 3):
    ch = num(M['chosen'])
    if ch >= 3 and c[ch - 3][0].startswith(('Alien', 'Doom', 'Tempest 2000')): key('a', 60); shot(f'a{ch}'); print(c[ch - 3][0], 'A: mode', num(M['mode'])); key('b', 120); print('  B: mode', num(M['mode'])); shot(f'b{ch}'); break
    key('right', 14)
do('quit'); C.unlink(missing_ok=True); print('fine')
