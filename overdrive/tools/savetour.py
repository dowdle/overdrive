#!/usr/bin/env python3
"""tools/savetour.py swarm|winds|jongg: after FAKE_CARD=1 builds of the games and the menu: changes something in the game, goes to the
menu and into the game again: is it still there? Pictures in build/shots"""
import json, re, subprocess, sys, time
from pathlib import Path
P = Path(__file__).resolve().parent.parent; what = sys.argv[1]; S = P / 'build/shots'; S.mkdir(exist_ok=True); T = time.time(); n = 0
def sym(f): return {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', f.read_text(), re.M))}
J = P.parent; M = sym(P / 'build/menu.sym'); g, G = {'jongg': (0, J / 'jagmahjongg/build/jagjongg.sym'), 'winds': (1, J / 'fourwinds/build/fourwinds.sym'), 'swarm': (2, J / 'jagswarm/build/jagswarm.sym')}[what]; G = sym(G)
p = subprocess.Popen([str(J / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/overdrive.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c, r); return r
def run(k):
    global n
    do(f'run {k}'); n += k
def mem(a, k=4): return bytes.fromhex(do(f'mem {a:X} {k}')['hex'])
def num(a): return int.from_bytes(mem(a), 'big', signed=True)
def key(k, w=12): do('pad ' + k); run(4); do('pad none'); run(w)
def shot(s): do(f'shot {S}/save_{what}_{s}.png')
start = (P / 'build/menu.img').read_bytes()[0x2000:0x2020]
def menu():
    a = n
    while num(M['mode']) != 1 or not 0 <= num(M['chosen']) <= 2 or mem(0x6000, 32) != start: run(10); assert n - a < 1200, 'no menu'
    run(30)
def enter():
    while num(M['chosen']) != g: key('right')
    key('b', 360)
def leave(): do('pad star+hash'); run(8); do('pad none'); run(60); do('pad star+hash'); run(230); do('pad none'); menu()
def files(): return {mem(0x1F0010 + i * 1048, 20).split(b'\0')[0].decode(): mem(0x1F0010 + i * 1048 + 24, 64).hex() for i in range(4) if mem(0x1F0010 + i * 1048, 1) != b'\0'}
menu(); shot('menu'); enter()
if what == 'swarm':
    key('b', 100); key('6'); bugs = int(re.search(r'define BUGS (\d+)', (J / 'jagswarm/game.h').read_text())[1])
    H = next(a for a in (G['g'] + bugs * s + 4 for s in (28, 30, 32)) if num(a + 8) == 3 and num(a + 4) == 1)       # lives and wave behind it
    do(f"write {H:X} 0001E240"); run(5); do('pad star+hash'); run(8); do('pad none'); run(60); shot('first'); state = lambda: (num(H), num(G['music_on']))
    assert state() == (123456, 0), state()
elif what == 'winds':
    for k in ('right', 'right'): key(k)
    key('b', 40); key('b'); key('down'); key('down'); key('b'); shot('options'); do(f"write {G['played']:X} 00000007"); do(f"write {G['won']:X} 00000002"); key('a', 60); state = lambda: (mem(G['set'], 8).hex(), num(G['played']), num(G['won'])); assert state()[0] != '0101010000010100' and state()[1:] == (7, 2), state()
else:
    state = lambda: mem(G['best'], 38 * 4).hex()
    key('6', 60); a = state(); w = mem(G['word_'], 128).hex(); state = lambda: mem(G['word_'], 128).hex()
want = state(); leave(); shot('back'); f = files(); print('files:', {k: v[:40] for k, v in f.items()}); assert len(f) == 1
do('write 4000 00000000') if False else None
enter(); shot('again'); got = state(); assert got == want, (want, got); print(what, 'kept', str(want)[:60], round(time.time() - T), 's'); do('quit')
