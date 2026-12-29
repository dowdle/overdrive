#!/usr/bin/env python3
"""tools/hotkeytest.py ROM OUTDIR [restart|play]: the hotkey in this game, in the emulator: the file is changed as hook_chunk() in import.h does, the menu lies behind it (no memory
banks here, so the way back goes to $C00000 and function 6 is a rts). Pictures with and without the hotkey must be alike; a second of Pause + Option must not leave, 3 must.
restart: after the game's own * and #. play: after many presses of B, then * and #, then B again."""
import os, json, re, struct, subprocess, sys
from pathlib import Path
from PIL import Image
P = Path(__file__).resolve().parent.parent; f = Path(sys.argv[1]); O = Path(sys.argv[2]); raw = f.read_bytes(); tag = re.sub(r'\W+', '', f.stem.split('(')[0]); b = bytearray(raw); hook = []
sites = sorted([(m.start(), 2) for m in re.finditer(rb'(?s)\x21\xfc....\x01\x00', raw)] + [(m.start(), 2) for m in re.finditer(rb'(?s)\x23\xfc....\x00\x00\x01\x00', raw)])
for a, k in sites:
    to = struct.unpack('>I', raw[a + 2:a + 6])[0]
    if a & 1 or to & 1 or not (0x400 <= to < 0x200000 or 0x802000 <= to < 0x800000 + len(raw)) or len(hook) == 8 or (a & 0xffff) > 0xfff6: continue
    b[a + 2:a + 6] = struct.pack('>I', 0xDFC000 + 12 * len(hook)); hook.append(to)
late = {}
for k in re.findall(r'\{ "[^}]*\}', (P / 'known.h').read_text()):           # the packed games of known.h, by the sum of import.s
    v = [int(x.strip().rstrip('u'), 0) for x in k.strip('{} ').split('",')[-1].split(',')]
    if len(v) == 7: late[v[1]] = v[3:]
total = 0
for x in struct.unpack(f'>{len(raw) // 4}I', raw): total = ((total << 1 | total >> 31) + x) & 0xffffffff
L = late.get(total)
if L:
    jump, to, place, routine = L; assert raw[jump:jump + 4] == struct.pack('>I', to); n = len(hook); hook.append(routine); b[jump:jump + 4] = struct.pack('>I', 0xDFC060)
sys.path.insert(0, str(P / 'tools')); import mkhooks
C = next((mkhooks.changes(n, raw) for n in mkhooks.PATCHES if f.stem.startswith(n)), None)      # the games of hooks.s
for a, v in C or (): b[a:a + 2] = v.to_bytes(2, 'big')
if not hook and not C: print(json.dumps([tag, 'no place'])); sys.exit()
b = b.ljust(0x600000, b'\xff'); 
if len(raw) <= 0x200000:                       # the windows of a small cartridge repeat it: Flip Out! looks
    for a in range(len(raw), 0x400000, len(raw)): b[a:a + len(raw)] = b[:len(raw)]
s = (P / 'build/start.bin').read_bytes(); m = (P / 'build/menu.img').read_bytes(); START = 0x410000 if len(raw) > 0x400000 else 0x400000; b[START:START + len(s)] = s; b[0x4C0000:0x4C0000 + len(m)] = m
for i, to in enumerate(hook): b[0x5FC000 + i * 12:0x5FC00C + i * 12] = b'\x2f\x3c' + struct.pack('>I', to) + (b'\x4e\x75\x00\xdf\xc1\x00' if C else b'\x4e\xf9\x00\xdf\xc1\x00')
if L: jump, to, place, routine = L; b[0x5FC060:0x5FC07C] = b'\x0c\xb9' + struct.pack('>II', routine, place) + b'\x66\x0a\x23\xfc' + struct.pack('>II', 0xDFC000 + 12 * n, place) + b'\x4e\xf9' + struct.pack('>I', to)
h = (P / 'build/hotkey.bin').read_bytes(); b[0x5FC100:0x5FC100 + len(h)] = h; x = (P / 'build/hooks.bin').read_bytes(); b[0x5FD000:0x5FD000 + len(x)] = x; b[0x5FE000:0x5FF000] = b'\x4e\x75' * 0x800; b[0x5FF000:0x5FF024] = b'GDXX' + bytes(28) + (0x800000 + START).to_bytes(4, 'big')
t = O / f'{tag}_hk.j64'; t.write_bytes(b); M = {a: int(c, 16) for a, c in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', (P / 'build/menu.sym').read_text(), re.M))}; lits = []; out = {}
for which in (f, t):
    p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(which), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
    def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c[:60], str(r)[:200]); return r
    def menu(): return do(f"mem {M['mode']:X} 4")['hex'] == '00000001' and int(do('regs 68k')['pc'], 16) < 0x60000 and int(do('mem 100 4')['hex'], 16) == M['jc_vbl']
    if C and which == t: do('write 100 00DFD000'); do('write F4 00DFD004')
    lit = []
    for k in range(6):
        do('run 150'); q = O / f'{tag}_{"hk" if which == t else "o"}{k}.png'; do(f'shot {q}'); g = Image.open(q).convert('L').histogram(); lit.append(100 * sum(g[25:]) // sum(g))
    lits.append(lit)
    if which == t:
        if sys.argv[3:]:
            if sys.argv[3] == 'play':
                for k in range(14): do('pad b'); do('run 6'); do('pad none'); do('run 220')
                do(f'shot {O}/{tag}_play.png')
            do('pad star+hash'); do('run 20'); do('pad none'); do('run 700'); do(f'shot {O}/{tag}_again.png')
        out['vector'] = do('mem 100 4')['hex']; out['count'] = do('mem F8 4')['hex']; do('pad pause+option'); do('run 60'); do('pad none'); do('run 120'); out['after 1 s'] = menu()
        do('pad pause+option'); do('run 190'); do('pad none'); n = 0
        while not menu() and n < 400: do('run 10'); n += 10
        do('run 30'); out['after 3 s'] = menu(); do(f'shot {O}/{tag}_back.png')
    p.kill()
(os.environ.get("KEEP") or t.unlink()); print(json.dumps([tag, len(hook), lits, out]))
