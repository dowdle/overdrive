#!/usr/bin/env python3
"""A robot plays build/fourwinds.j64 in jagrun; pictures go to build/shots. python3 tools/play.py lessons|hands [number] [seed]
SET="0=1 3=1" changes settings by number (see main.c). Hands: it throws what the coach says (or, with DUMB=1, anything).
Exit 1 if fewer hands than asked for were finished in TIME seconds (200 for each hand if not given)."""
import json, os, random, subprocess, sys, time
from pathlib import Path
P = Path(__file__).resolve().parent.parent; what = sys.argv[1]; many = int(sys.argv[2]) if len(sys.argv) > 2 else 3; seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
S = P / 'build/shots' / os.environ.get('SHOTS', what); S.mkdir(parents=True, exist_ok=True); random.seed(seed)
p = subprocess.Popen([str(Path(os.environ.get('JAGTOOLS', P.parent / 'sdk/jaguar-tools')) / 'bin/jagrun'), str(P / 'build/fourwinds.j64'), '--sym', str(P / 'build/fourwinds.sym'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True)
p.stdout.readline(); syms = {}; shots = 0; fields = 0; began = time.time()
def do(c):
    p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def addr(n):
    if n not in syms: syms[n] = int(next(str(v) for k, v in do('sym ' + n).items() if k in ('addr', 'address', 'value')), 16)
    return syms[n]
def mem(n, off=0, size=4): return bytes.fromhex(do(f'mem {addr(n) + off:X} {size}')['hex'])
def num(n, off=0): return int.from_bytes(mem(n, off), 'big', signed=True)
def run(n):
    global fields
    do(f'run {n}'); fields += n
def key(k, n=5): do('pad ' + k); run(3); do('pad none'); run(n)
def shot(n): do(f'shot {S / n}.png')
def text(): return [mem('msg', i * 56, 56).split(b'\0')[0].decode() for i in range(5)]
for _ in range(80):
    run(10)
    if num('buttons') == 3: break
run(20); shot('title')
for i in range(seed * 7 % 31): run(1)
a = addr('set')
for v in os.environ.get('SET', '').split():
    k, v = v.split('='); old = mem('set', int(k) & ~3, 4); b = bytearray(old); b[int(k) & 3] = int(v); do(f"write {a + (int(k) & ~3):X} {b.hex()}")
if what == 'lessons':
    key('b'); run(10); shot('list')
    first, last = int(os.environ.get('FROM', 1)) - 1, int(os.environ.get('TO', 9))
    for _ in range(first): key('down', 12)
    for l in range(first, last):
        assert num('lesson') == l and num('mode') == 1, (l, num('lesson'), num('mode'))
        key('b', 40); st = -1
        for page in range(8):
            assert num('step') == page, (l, page, num('step')); n = num('row2', 48); ok = list(mem('row2', 16, 16))[:n]
            shot(f'{l + 1}_{page + 1}')
            if any(ok):
                if not ok[0]: key('b', 14); assert num('answer') == 2, 'wrong not seen'; shot(f'{l + 1}_{page + 1}_wrong') if l < 2 else None
                for _ in range(ok.index(1)): key('right', 12)
                key('b', 14); assert num('answer') == 1, ('right not seen', l, page); shot(f'{l + 1}_{page + 1}_right')
            key('b', 14)
            if num('step') != page + 1 or num('lesson') != l: break
        print('lesson', l + 1, 'pages', page + 1, flush=True)
    if last < 9: do('quit'); sys.exit()
    key('b', 40); shot('10_1'); key('b', 100); shot('10_deal'); what = 'hands'; many = 1; assert num('guided') == 1
else:
    key('right', 10); key('b', 30)
results = []; seen = set()
def once(n):
    if n not in seen: seen.add(n); shot(n)
turns = 0; won = 0
def choosing(): return num('mode') == 2 and not num('buttons') and num('hand_n') % 3 == 2 and text()[1].startswith('Throw a tile')      # mode is 2 a little earlier, before the hand is sorted and a kong or mahjong is asked about
began = time.time(); limit = float(os.environ.get('TIME', 200 * many))       # the lessons before do not count
while len(results) < many and time.time() - began < limit:
    m = num('mode')
    if m == 5 and num('buttons') == 2:
        shot(f'result{len(results) + 1}'); results.append(text()); print('hand', len(results), 'over after', turns, 'turns', flush=True); key('b', 20); continue
    if m == 2 and not num('buttons'):
        run(12)
        if not choosing(): continue
        n, cur, adv = num('hand_n'), num('cur'), num('advised'); hand = list(mem('hand', 0, 16))[:n]; turns += 1
        once(f'turn{turns}') if turns in (1, 2, 5, 9, 14) else None
        to = random.randrange(n) if os.environ.get('DUMB') or adv not in hand else hand.index(adv)
        while cur != to and choosing() and num('hand_n') == n:
            key('right' if to > cur else 'left', 3); c = num('cur')
            for _ in range(20):
                if c != cur: break
                run(2); c = num('cur')
            cur = c
        if cur != to: continue                                 # something else came up: look again
        for _ in range(12):
            if num('hand_n') == n and num('mode') == 2: run(1)
        key('b', 4)
    elif m == 3 and num('buttons'):
        run(12); tx = text(); once('ask_' + ('win' if any('complete' in s for s in tx) else 'kong' if any('all four' in s for s in tx) else 'claim' + str(len([s for s in seen if s.startswith('ask_claim')]) % 4)))
        key('b', 6)
    elif os.environ.get('SKIP'): key('b', 3)
    else: run(6)
    if m == 4 and turns in (6, 12): once(f'other{turns}')
shot('last'); print(what, len(results), 'hands', turns, 'turns of mine,', fields, 'fields, slowest thinking', num('thinking'), 'fields; tiles', num('t', 0), text())
do('quit')
if len(results) < many: sys.exit(f'FAILED: {len(results)} of {many} hands finished in {limit:.0f} seconds')
