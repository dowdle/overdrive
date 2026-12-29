#!/usr/bin/env python3
"""tools/helptest.py: walks through the help in the emulator: every page as a picture (build/shots/help_*.png), the way there and back, topics opened from the list."""
import json, re, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; sy = {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', (P / 'build/menu.sym').read_text(), re.M))}
p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/overdrive.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def num(a): return int.from_bytes(bytes.fromhex(do(f'mem {sy[a]:X} 4')['hex']), 'big', signed=True)
def key(k, w=12): do('pad ' + k); do('run 4'); do('pad none'); do(f'run {w}')
def shot(n): do(f'shot {P}/build/shots/help_{n}.png')
t = (P / 'help_text.h').read_text(); T, N = (int(re.search(rf'#define {n} (\d+)', t)[1]) for n in ('TOPICS', 'PAGES')); first = [int(x) for x in re.search(r'topic_page\[.*?\{(.*?)\}', t)[1].split(',')]
do('run 200'); shot('menu'); assert num('mode') == 1; key('c'); assert (num('mode'), num('help_page')) == (5, -1); shot('topics')
key('b')
for i in range(N): assert num('help_page') == i, (i, num('help_page')); shot(f'{i:02}'); key('right')
assert num('help_page') == N - 1; key('left'); assert num('help_page') == N - 2; key('a'); assert num('help_page') == -1
for i in range(T): key('up')
for i in range(T):
    assert num('topic_at') == i; key('b'); assert num('help_page') == first[i]; key('a'); assert num('help_page') == -1; key('down')
key('a', 40); assert num('mode') == 1; shot('after'); c = num('chosen'); key('right'); assert num('chosen') != c; key('b', 420); shot('game'); print('fine,', T, 'topics', N, 'pages'); do('quit')
