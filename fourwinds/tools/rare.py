#!/usr/bin/env python3
"""Forces what seldom happens by changing the wall and my hand. tools/rare.py claim|own|kong|empty ; pictures in build/shots/rare"""
import json, re, subprocess, sys, time
from pathlib import Path
P = Path(__file__).resolve().parent.parent; what = sys.argv[1]; S = P / 'build/shots/rare'; S.mkdir(parents=True, exist_ok=True); T = time.time()
sy = {}
for a, b in re.findall(r'^(\w+) (\w+)', (P / 'build/fourwinds.sym').read_text(), re.M): sy.setdefault(a, int(b, 16)) if re.fullmatch('[0-9A-Fa-f]{6}', b) else None
p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/fourwinds.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def mem(a, n=4): return bytes.fromhex(do(f'mem {a:X} {n}')['hex'])
def num(n): return int.from_bytes(mem(sy[n]), 'big')
def poke(a, b): do(f'write {a:X} {bytes(b).hex()}')
def key(k, n): do('pad ' + k); do('run 3'); do('pad none'); do(f'run {n}')
def text(): return [mem(sy['msg'] + 56 * i, 56).split(b'\0')[0].decode() for i in range(5)]
do('run 235'); poke(sy['set'] + 5, [2]); key('right', 10); key('b', 20)
t = sy['t']; WALL, NEXT, LAST = t + 356, t + 492, t + 496; n = 0; rigged = 0
def ready(face_tiles): poke(t, [face_tiles.count(i) for i in range(34)])
while time.time() - T < 45:
    m = num('mode')
    if m == 2 and not num('buttons') and rigged < 1:
        do('run 15')
        if num('hand_n') != 14: key('b', 8); continue
        # chow 1-3, 4-6, pung 7 of characters, a pair of south winds, 5 and 6 of dots; the drawn one stays
        d = int.from_bytes(mem(t + 516), 'big'); base = [0, 1, 2, 3, 4, 5, 6, 6, 6, 28, 28, 22, 23]
        if what == 'kong': base = [0, 1, 2, 3, 4, 5, 9, 9, 9, 28, 28, 22, 24]
        if what == 'claim': base = [0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 8, 8]
        ready(base + [d]); nx = int.from_bytes(mem(NEXT), 'big')
        if what == 'empty': poke(NEXT, (int.from_bytes(mem(LAST), 'big') - 9).to_bytes(4, 'big'))
        elif what == 'claim': poke(WALL + nx, [4, 5, 2, 9] * 8)
        else: poke(WALL + nx, [{'claim': 33, 'own': 24, 'kong': 9}[what]] * 40)
        rigged = 1; key('right', 4); do('run 4')
        for _ in range(16):
            if mem(sy['hand'] + num('cur'), 1)[0] == d and num('cur') == 13: break
            key('right', 8)
        key('b', 6); continue
    if m == 3 and num('buttons'):
        do('run 12'); n += 1; do(f'shot {S}/{what}{n}.png'); print(text(), flush=True); own = any('You' == x[:3] and 'draw' in x or 'MAHJONG' in x or 'all four' in x for x in text())
        key('a' if (what in ('own', 'kong') or what == 'claim' and not any('With it your hand' in x for x in text())) and not own else 'b', 8)
        if n > 4 and what == 'kong': break
        continue
    if m == 5: do('run 20'); do(f'shot {S}/{what}_end.png'); do('pad b'); do('run 3'); do('pad none'); do('run 40'); do(f'shot {S}/{what}_result.png'); print('result shown', flush=True); break
    key('b', 4) if m == 4 or rigged else do('run 6')
do(f'shot {S}/{what}_last.png'); print(what, 'mode', num('mode')); do('quit')
