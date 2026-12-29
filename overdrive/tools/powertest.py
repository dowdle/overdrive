#!/usr/bin/env python3
"""tools/powertest.py [skip]: starts a built-in game and looks at the power-on picture: build/shots/pw_*.png, its time and how many pictures it shows; skip: B ends it at once."""
import json, re, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; S = P / 'build/shots'; M = {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', (P / 'build/menu.sym').read_text(), re.M))}; skip = 'skip' in sys.argv
p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/overdrive.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
num = lambda a: int(do(f"mem {M[a]:X} 4")['hex'], 16)
do('run 200'); do('pad b'); do('run 4'); do('pad none'); n = 0; q = 0
while not 0 < num('power_t') < 20: do('run 2'); n += 2; assert n < 600
if skip: do('run 30'); do('pad b'); do('run 4'); do('pad none')
last = 0; k = 0; most = 0; prev = num('power_shown')
while n < 1200:
    t = num('power_t')
    if t < last or q > 12: break
    if not skip and t // 12 != last // 12: do(f'shot {S}/pw_{t // 12:02}.png')
    prev = num('power_shown') if t >= last else prev
    q = q + 1 if t == last else 0; last = t; do('run 3'); n += 3
print('ended at', last, 'pictures', prev); do('run 200'); do(f'shot {S}/pw_game.png'); print('pc', do('regs 68k')['pc']); do('quit')
