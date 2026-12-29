#!/usr/bin/env python3
"""tools/chiptest.py swarm|winds: the game in its own cartridge without a card: is a change still there after a new start (save chip)?"""
import json, re, subprocess, sys
from pathlib import Path
J = Path(__file__).resolve().parent.parent.parent; what = sys.argv[1]; B = {'winds': J / 'fourwinds/build/fourwinds', 'swarm': J / 'jagswarm/build/jagswarm'}[what]
G = {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', B.with_suffix('.sym').read_text(), re.M))}
p = subprocess.Popen([str(J / 'sdk/jaguar-tools/bin/jagrun'), str(B.with_suffix('.j64')), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def mem(a, k=4): return do(f'mem {a:X} {k}')['hex']
def key(k, w=12): do('pad ' + k); do('run 4'); do('pad none'); do(f'run {w}')
do('run 400'); print('place', mem(G['save_place']))
if what == 'swarm':
    H = G['g'] + 40 * 28 + 4; key('b', 100); key('6'); do(f'write {H:X} 0001E240'); do('pad star+hash'); do('run 8'); do('pad none'); state = lambda: (mem(H), mem(G['music_on']))
else:
    key('right'); key('right'); key('b', 40); key('b'); key('down'); key('down'); key('b'); do(f"write {G['played']:X} 00000007"); key('a', 60); state = lambda: (mem(G['set'], 8), mem(G['played']))
do('run 120'); want = state(); do(f"write {G['g'] if what == 'swarm' else G['played']:X} 00000063"); do('set 68k pc=802000'); do('run 400'); got = state(); print(what, want, got); assert want == got; do('quit')
