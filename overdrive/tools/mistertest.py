#!/usr/bin/env python3
"""tools/mistertest.py GDBIOS_DIR IMAGE swarm|winds|jongg: the normal cartridge in jagrun with the card code of MiSTer's core (gdbios.bin,
gdext.bin; their hardware window moved from $F16000 to memory at $1F0000) and this script as the card: sectors come from a copy of IMAGE.
Changes something in the game, goes to the menu and back: read from the card again? Then the file is looked at with mtools."""
import json, re, shutil, subprocess, sys, time
from pathlib import Path
D, I, what = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]; P = Path(__file__).resolve().parent.parent; J = P.parent; T = time.time(); n = 0
C = P / f'build/card_{what}.img'; shutil.copyfile(I, C); card = open(C, 'r+b'); reads = writes = 0
def sym(f): return {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', f.read_text(), re.M))}
M = sym(P / 'build/menu.sym'); g, G = {'jongg': (0, J / 'jagmahjongg/build/jagjongg.sym'), 'winds': (1, J / 'fourwinds/build/fourwinds.sym'), 'swarm': (2, J / 'jagswarm/build/jagswarm.sym')}[what]; G = sym(G)
p = subprocess.Popen([str(J / 'sdk/jaguar-tools/bin/jagrun'), str(P / 'build/overdrive.j64'), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c[:80], r); return r
def mem(a, k=4): return bytes.fromhex(do(f'mem {a:X} {k}')['hex'])
def num(a): return int.from_bytes(mem(a), 'big', signed=True)
def put(a, b):
    for i in range(0, len(b), 256): do(f'write {a + i:X} {b[i:i + 256].hex()}')
def moved(f): return re.sub(rb'\x00\xf1([\x60-\x6f])(?=.)', lambda m: b'\x00\x1f' + bytes([m[1][0] - 0x60]), (D / f).read_bytes(), flags=re.S)
W = 0x1F0000; put(W, bytes(4096)); put(W + 0x40, moved('gdext.bin')); put(0x2000, moved('gdbios.bin')); put(W + 0x1C, b'\0\x04')
put(0x3FE0, b'GDOK' + bytes((1, 0x13, 0, 0)) + b'KEPT'[:0] + bytes.fromhex('4B454550')); do(f'watch {W + 0x1C:X} 2 w')
def run(k):
    global n, reads, writes
    end = n + k
    while n < end:
        r = do(f'run {end - n}'); n += r['fields_run']
        if r.get('reason', '') and r.get('stopped') and r['reason'] not in ('done', 'fields'):
            c = int.from_bytes(mem(W + 0x1C, 2), 'big')
            if c & 7 and c != 4 or c & 0x100 and c & 7:
                lba = int.from_bytes(mem(W + 0x10), 'big') + (1 if c & 4 else 0); buf = W + (0xA00 if c & 0x100 else 0x800); card.seek(lba * 512); assert lba * 512 < C.stat().st_size
                if c & 2: card.write(mem(buf, 512)); writes += 1
                else: put(buf, card.read(512)); reads += 1
                put(W + 0x10, lba.to_bytes(4, 'big'))
            put(W + 0x1C, b'\0\x04')
def key(k, w=12): do('pad ' + k); run(4); do('pad none'); run(w)
start = (P / 'build/menu.img').read_bytes()[0x2000:0x2020]
def menu():
    a = n
    while num(M['mode']) != 1 or num(M['step_']) or not 0 <= num(M['chosen']) <= 2 or mem(0x6000, 32) != start: run(10); assert n - a < 1500, 'no menu'
    run(30); assert num(M['card']) == 1, 'the menu sees no card'
def enter():
    while num(M['chosen']) != g: key('right')
    key('b', 780); assert num(G['save_place']) == 2, 'the game sees no card'
def leave(): do('pad star+hash'); run(8); do('pad none'); run(60); do('pad star+hash'); run(230); do('pad none'); menu()
menu(); do(f'shot {P}/build/shots/mister_menu.png'); print('menu with card', reads, 'sectors read'); enter()
if what == 'swarm':
    key('b', 100); key('6'); H = G['g'] + 40 * 28 + 4; put(H, bytes.fromhex('0001E240')); do('pad star+hash'); run(8); do('pad none'); run(60); state = lambda: (num(H), num(G['music_on']))
elif what == 'winds':
    for k in ('right', 'right'): key(k)
    key('b', 40); key('b'); key('down'); key('down'); key('b'); put(G['played'], bytes((0, 0, 0, 7))); key('a', 60); state = lambda: (mem(G['set'], 8).hex(), num(G['played']))
else: key('6', 60); state = lambda: mem(G['word_'], 128).hex()
want = state(); leave(); enter(); got = state(); assert got == want, (want, got); assert num(G['save_bad']) == 0; do('quit'); card.close()
print(what, 'kept', str(want)[:50], '-', reads, 'sectors read,', writes, 'written,', round(time.time() - T), 's')
print(subprocess.run(['mdir', '-i', str(C), '::/'], capture_output=True, text=True).stdout.split('Directory')[1]); print(subprocess.run(['fsck.fat', '-n', str(C)], capture_output=True, text=True).stdout)
