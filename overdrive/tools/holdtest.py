#!/usr/bin/env python3
"""tools/holdtest.py CART GAME plain|odd|gap|busy: * and # held in game 0 or 1 or 2: does the menu come? odd: the mouse search takes the port for odd again
and again; gap: the buttons drop out for 2 fields twice a second; busy: the save chip never gets ready (JagJongg)"""
import json, re, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; J = P.parent; cart, g, how = sys.argv[1], int(sys.argv[2]), sys.argv[3]
def sym(f): return {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', f.read_text(), re.M))}
G = sym([J / 'jagmahjongg/build/jagjongg.sym', J / 'fourwinds/build/fourwinds.sym', J / 'jagswarm/build/jagswarm.sym'][g])
p = subprocess.Popen([str(J / 'sdk/jaguar-tools/bin/jagrun'), cart, '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def key(k, w=12): do('pad ' + k); do('run 4'); do('pad none'); do(f'run {w}')
code = lambda: do('mem 6000 32')['hex'].lower()
do('run 200'); menu = code()
for _ in range(g): key('right')
key('b', 400)
if g == 1: key('right')
key('b', 200); assert code() != menu
keys = 'pause+option' if how == 'hotkey' else 'star+hash'; came = 0; do('pad ' + keys)
for f in range(0, 480, 10):
    if how == 'odd' and f % 30 == 0: do(f"write {G['passes']:X} 0101")
    if how == 'busy': do(f"write {0x165CE8 + 260:X} 00000001")
    if how == 'gap' and f % 30 == 20: do('pad none'); do('run 2'); do('pad star+hash'); do('run 8')
    else: do('run 10')
    if code() == menu: came = f + 10; break
print(Path(cart).name, 'game', g, how, f'menu after {came} fields' if came else 'NO MENU'); do('quit')
