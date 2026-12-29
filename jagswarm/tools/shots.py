#!/usr/bin/env python3
"""Plays the built cartridge in jagrun with a simple robot, checks the speed and writes pictures to build/shots."""
import json, os, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; S = P / 'build' / os.environ.get('SHOTS', 'shots'); S.mkdir(parents=True, exist_ok=True)
class Jag:
    def __init__(j):
        j.p = subprocess.Popen([str(Path(os.environ.get('JAGTOOLS', P.parent / 'sdk/jaguar-tools')) / 'bin/jagrun'), str(P / 'build/jagswarm.j64'), '--sym', str(P / 'build/jagswarm.sym'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True)
        j.p.stdout.readline(); j.s = {}
    def do(j, c):
        j.p.stdin.write(c + '\n'); j.p.stdin.flush(); r = json.loads(j.p.stdout.readline()); assert r['ok'], (c, r); return r
    def mem(j, name, off=0, n=4):
        if name not in j.s: j.s[name] = int(next(str(v) for k, v in j.do('sym ' + name).items() if k in ('addr', 'address', 'value')), 16)
        return bytes.fromhex(j.do(f'mem {j.s[name] + off:X} {n}')['hex'])
    def ints(j, name, off, n): b = j.mem(name, off, 4 * n); return [int.from_bytes(b[i:i + 4], 'big', signed=True) for i in range(0, 4 * n, 4)]
    def shot(j, n): j.do(f'shot {S / n}.png')
    def run(j, n): j.do(f'run {n}')
j = Jag()
for _ in range(60):
    j.run(5)
    if j.do('sym jc_vlate') and j.ints('star', 0, 1)[0] | j.ints('star', 16, 1)[0]: break
j.run(60); j.shot('title')
if os.environ.get('TITLE'):
    for i in range(49): j.run(33); j.shot(f'title{i}')
    print('title: missed lists', int.from_bytes(j.mem('jc_vlate', 0, 2), 'big')); j.do('quit'); sys.exit()
j.do('pad b'); j.run(4); j.do('pad none'); j.run(4)
assert j.ints('mode', 0, 1) == [1]
names = 'score high wave lives over x y dead safe gone twin lost lost_x lost_y captive holder cx cy cturn cool clock left next_dive extra rest bonus hits prize groups gap gun gun_time shield capsule capx capy given offers bhp bfull bx by bt'.split()
want = {130: 'entry1', 200: 'entry2', 260: 'entry3', 330: 'entry4', 420: 'entry5', 520: 'entry6'}; seen = set()
fields = int(sys.argv[1]) if len(sys.argv) > 1 else 2400
t = 0; pad = ''
if len(sys.argv) > 2:                                      # start at a later wave
    j.mem('g'); j.do(f"write {j.s['g'] + 1120 + 8:X} {int(sys.argv[2]):08X}")
if os.environ.get('LIVES'):
    j.mem('g'); j.do(f"write {j.s['g'] + 1120 + 12:X} {int(os.environ['LIVES']):08X}")
if os.environ.get('BONUS'):                                 # straight to a bonus stage: wave 3, 7 or 11
    j.mem('g'); a = j.s['g']; j.do(f"write {a + 1128:X} {int(os.environ['BONUS']) - 1:08X}"); j.do(f"write {a + 1120 + 4 * names.index('left'):X} 00000000")
    for i in range(40): j.do(f"write {a + i * 28 + 20:X} 00000000")
    want = {}; j.run(80)
    for i in range(6): want[300 + i * 150] = f'bonus{i}'
def state(): return dict(zip(names, j.ints('g', 1120, len(names)))), [(int.from_bytes(b[i + 16:i + 18], 'big', signed=True), int.from_bytes(b[i + 18:i + 20], 'big', signed=True), b[i + 20]) for b in [j.mem('g', 0, 1120)] for i in range(0, 1120, 28)]
while t < fields:
    g, bugs = state(); x, y = g['x'] >> 8, g['y'] >> 8; keys = []
    beam = [b for b in bugs[:4] if b[2] == 7]; live = [(abs(bx - x), bx) for n, (bx, by, s) in enumerate(bugs) if (2 <= s <= 7 or s == 9) and by < y - 10 and (n > 3 or g['captive'] or g['twin'] or g['left'] < 6)]
    if g['over']: break
    if beam and not g['captive'] and not g['twin'] and g['lives'] > 1:        # up into the beam
        keys = (['right'] if beam[0][0] > x + 1 else ['left'] if beam[0][0] < x - 1 else []) + (['up'] if y > 165 else [])
    elif g['captive'] == 1: keys = ['b'] if os.environ.get('FIGHT') else []
    elif g['captive'] == 2 and bugs[g['holder']][2] in (4, 5):                # one careful shot after the other at the queen
        bx = bugs[g['holder']][0]; keys = ['right'] if bx > x + 3 else ['left'] if bx < x - 3 else ['b'] if t % 40 < 5 else []
    elif live:
        bx = min(live)[1]; keys = (['right'] if bx > x + 3 else ['left'] if bx < x - 3 else []) + (['b'] if not any(abs(q[0] - x) < 14 and q[2] in (2, 3, 4, 5, 6) for q in bugs[:4]) or g['captive'] or g['twin'] or g['left'] < 6 else []) + (['down'] if y < 195 else [])
    if os.environ.get('LURE') and g['clock'] > 600 and not seen & {'beam', 'lure'} and any(b[2] == 4 for b in bugs[:4]):       # send a queen down
        i = [b[2] == 4 for b in bugs[:4]].index(True); a = j.s['g'] + i * 28; r = j.mem('g', i * 28 + 20, 4)
        j.do(f'write {a + 12:X} 00000000'); j.do(f'write {a + 20:X} 06{r[1:].hex()}'); seen.add('lure')
    for n, p in enumerate(os.environ.get('POWER', '').split()):       # capsules from the sky: 1 rapid 2 spread 3 shield 4 ship
        if g['clock'] >= 200 + 150 * n and ('p', n) not in seen:
            seen.add(('p', n)); a = j.s['g'] + 1120
            for k, v in (('capx', g['x']), ('capy', 120 * 256), ('capsule', int(p))): j.do(f'write {a + 4 * names.index(k):X} {v:08X}')
    if os.environ.get('POWER') and t % 100 == 0 and t > 200: j.shot(f'power{t}')
    if g['wave'] % 4 == 1 and g['wave'] > 1:
        if g['bhp'] and g['bt'] > 0 and not (live and min(live)[0] < 20) and not keys[1:]:
            d = (g['bx'] >> 8) - x; keys = (['right'] if d > 8 else ['left'] if d < -8 else []) + ['b']
        if t % 150 == 0: j.shot(f'boss{t}')
        if g['bhp'] == 0 and g['clock'] > 300 and g['rest'] == 0 and 'dying' not in seen: seen.add('dying'); j.run(30); t += 30; j.shot('dying')
        if 0 < g['rest'] < 200 and 'won' not in seen: seen.add('won'); j.shot('won'); print(t, 'won', g['prize'], g['score'])
    if os.environ.get('BOSSHP') and g['bt'] > 700 and g['bhp'] > int(os.environ['BOSSHP']): j.do(f"write {j.s['g'] + 1120 + 4 * names.index('bhp'):X} {int(os.environ['BOSSHP']):08X}")
    if g['captive'] == 1:
        k = seen.__len__(); j.shot(f'up{t}'); print(t, 'in the beam', y)
    new = '+'.join(keys) or 'none'
    if new != pad: j.do('pad ' + new); pad = new
    j.run(4); t += 4
    if os.environ.get('BONUS') and 'result' not in seen and t > 200 and not g['left']: seen.add('result'); j.run(50); t += 50; j.shot('result')
    if os.environ.get('BONUS') and t == 40:
        j.shot('intro')
        for k in ('pause', 'none'): j.do('pad ' + k); j.run(4)
        j.shot('break'); j.do('pad pause'); j.run(4); j.do('pad none'); j.run(4); pad = 'none'
    for k in [k for k in want if g['clock'] >= k]: j.shot(want.pop(k))
    now = [n for n, c in (('beam', beam), ('rise', g['captive'] == 1), ('held', g['captive'] == 2 and g['dead'] < 40), ('free', g['captive'] == 3), ('double', g['twin'])) if c]
    for n in now:
        if n not in seen or (n in ('beam', 'double') and n + '2' not in seen and t % 60 == 0):
            k = n if n not in seen else n + '2'; seen.add(k); j.shot(k); print(t, k, {a: g[a] for a in ('wave', 'lives', 'clock', 'left')})
print('end', t, {a: g[a] for a in ('score', 'wave', 'lives', 'left')}, 'missed fields', j.ints('late', 0, 1)[0], 'late lists', int.from_bytes(j.mem('jc_vlate', 0, 2), 'big'))
j.shot('end')
