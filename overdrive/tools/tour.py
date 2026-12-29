#!/usr/bin/env python3
"""tools/tour.py 0 1 2: from the menu into these games one after the other, plays a little, comes back; pictures in build/shots"""
import json, re, subprocess, sys, time
from pathlib import Path
P = Path(__file__).resolve().parent.parent; order = [int(a) for a in sys.argv[1:]]; tag = ''.join(sys.argv[1:]); S = P / 'build/shots'; S.mkdir(exist_ok=True); T = time.time()
def sym(f): return {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', f.read_text(), re.M))}
sy = sym(P / 'build/menu.sym')
p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/overdrive.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline(); n = 0
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def run(k):
    global n
    do(f'run {k}'); n += k
def num(a): return int(do(f'mem {sy[a]:X} 4')['hex'], 16)
def key(k, w=12): do('pad ' + k); run(4); do('pad none'); run(w)
def shot(s): do(f'shot {S}/{tag}_{s}.png')
def menu_up():
    a = n
    while num('mode') != 1 or num('step_') or num('chosen') > 2 or do('mem 6000 32')['hex'].lower() != start: run(10); assert n - a < 900, 'no menu'
    run(30); return n - a
start = (P / 'build/menu.img').read_bytes()[0x2000:0x2020].hex()
print('menu after', menu_up(), 'fields; GameDrive', hex(num('gamedrive')), flush=True); shot('menu')
for i, g in enumerate(order):
    while num('chosen') != g: key('right')
    if i == 0: shot(f'choose{g}')
    key('b', 30); shot(f'loading{g}'); run(750); shot(f'title{g}')
    if g == 1: key('right', 12)
    key('b', 200); shot(f'play{g}'); print('JagJongg extras:', int.from_bytes(bytes.fromhex(do(f"mem {sym(P.parent / 'jagmahjongg/build/jagjongg.sym')['extras']:X} 4")['hex']), 'big')) if g == 0 else None; print('game', g, 'runs', round(time.time() - T), 's', flush=True)
    do('pad star+hash'); run(20); do('pad none'); run(220); shot(f'left{g}'); assert do('mem 6000 32')['hex'].lower() != start, 'a short press left the game'
    key('b', 100); do('pad star+hash'); run(150); assert do('mem 6000 32')['hex'].lower() != start, 'too early'
    run(90); do('pad none'); w = menu_up(); print('back in the menu after', w, 'fields', flush=True); assert num('chosen') == g, 'other game chosen'
shot('end'); print('fine', round(time.time() - T), 's'); do('quit')
