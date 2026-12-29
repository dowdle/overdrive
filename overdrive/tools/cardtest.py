#!/usr/bin/env python3
"""tools/cardtest.py GDBIOS_DIR IMAGE all|own|jump|back: the cartridges of the card in the row of the menu (pictures build/shots/cm_*.png), IMAGE with all
games as short files, pictures of its own and a game without a label. all: every one is shown; own: overlays; jump: up and down, list, help; back: chosen again."""
import sys
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; how = sys.argv[3]; sys.argv[3] = 'swarm'
src = (P_ / 'tools/mistertest.py').read_text(); src = src[:src.index('start = (P /')].replace("card_{what}", "card_cm" + how).replace("Path(__file__).resolve().parent.parent", "P_"); exec(src)
if how == 'back':                         # as after a game that was started from the card: its name's sum below the programs
    v = 7
    for ch in b'Worms (USA, Europe).j64': v = (v * 31 + ch) & 0xffffffff
    put(0x3FF0, bytes.fromhex('57323036') + (v | 0x80000000).to_bytes(4, 'big'))
def shot(x): do(f'shot {P_}/build/shots/cm_{x}.png')
def text(a, k=42): return mem(a, k).split(b'\0')[0].decode()
def name(i): return text(0x158000 + i * STRUCT + 4)
def chosen(): return num(M['chosen'])
def go(what, k='right'):
    for _ in range(90):
        if chosen() >= 3 and name(chosen() - 3).startswith(what): return
        key(k, 10)
    raise SystemExit('not found: ' + what)
STRUCT = 62
while num(M['mode']) != 1: run(5); assert n < 1500, 'no menu'
N = num(M['carts_n']); print('ready after', n, 'fields,', reads, 'sectors,', N, 'cartridges'); run(10); names = [name(i) for i in range(N)]
assert names == sorted(names, key=str.lower) and not any(x.startswith('overdrive') for x in names), names
if how == 'all':
    shot('first'); key('left', 10); assert chosen() == N + 2; shot('last'); a = n; key('right', 10); key('right', 10); key('right', 10)
    slow = []
    for i in range(N):
        key('right', 0); a = n
        while chosen() != i + 3 or num(M['shown']) != i + 3: run(1); assert n - a < 60, ('slow', i, names[i])
        slow.append((n - a + 4, names[i])); run(3)
        if i % 3 == 1: shot(f'{i:02}')
    key('right', 8); assert chosen() == 0; print('slowest steps in fields', sorted(slow)[-3:]); print('fine')
elif how == 'own':
    go('Alien'); key('a', 30); assert num(M['mode']) == 7; shot('avp0'); key('right', 30); shot('avp1'); key('right', 30); key('right', 30); assert num(M['sheet_at']) == 0; key('left', 30); assert num(M['sheet_at']) == 2; shot('avp2'); key('a', 30); assert num(M['mode']) == 1
    go('Another'); shot('own'); key('a', 40); shot('own1'); key('right', 40); shot('own2'); key('a', 30); go('Cyber'); key('a', 30); shot('cyber'); key('a', 30); go('Doom'); key('a', 30); shot('doom'); key('a', 30); go('Iron Soldier 2'); key('a', 30); assert num(M['mode']) == 1; go('My_Own'); shot('plain'); do('pad b'); run(4); do('pad none')
    for i in range(6): run(5); shot(f'zoom{i}')
    print('fine')
elif how == 'jump':
    seen = []
    for _ in range(40):
        key('down', 10); c = chosen(); seen.append(c)
        if c == 0: break
    letters = [names[c - 3][0].lower() for c in seen[:-1]]; assert letters == sorted(set(x[0].lower() for x in names)), letters; key('up', 10); assert names[chosen() - 3][0].lower() == letters[-1]; key('up', 10); assert names[chosen() - 3][0].lower() == letters[-2] and chosen() == seen[-3], (chosen(), seen)
    key('option', 40); assert num(M['mode']) == 2; shot('list'); key('a', 40); assert num(M['mode']) == 1; key('c', 30); assert num(M['mode']) == 5; key('a', 40); assert num(M['mode']) == 1; print('fine')
elif how == 'back':
    assert name(chosen() - 3).startswith('Worms'), chosen(); go('Skyhammer', 'left'); key('b', 60); a = n
    while num(M['mode']) != 3: run(10); assert n - a < 1500, 'does not load'
    run(10); shot('loaded'); print('result', num(M['result'])); key('a', 160); assert num(M['mode']) == 1 and name(chosen() - 3).startswith('Skyhammer'); shot('again'); print('fine')
card.close(); do('quit')
