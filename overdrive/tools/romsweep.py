#!/usr/bin/env python3
"""tools/romsweep.py OUTDIR ROM: the cartridge ROM (up to 4 MB) by itself and started from the menu with start_cart at two moments, in the emulator: 1000 fields alone,
then 800 with button B now and then. Writes one line: of 12 pictures the lit part in %, and how many differ. Pictures in OUTDIR. The memory banks and the
loading from the card are not part of this (importtest.py): the ROM is at $800000 already, the menu behind it."""
import json, re, subprocess, sys, zlib
from pathlib import Path
from PIL import Image
P = Path(__file__).resolve().parent.parent; O = Path(sys.argv[1]); f = Path(sys.argv[2]); raw = f.read_bytes(); tag = re.sub(r'\W+', '', f.stem.split('(')[0])
sy = {a: int(b, 16) for a, b in reversed(re.findall(r'^(\w+) ([0-9A-Fa-f]{6})\b', (P / 'build/menu.sym').read_text(), re.M))}
b = bytearray(raw.ljust(0x600000, b'\xff')); e = int.from_bytes(b[0x404:0x408], 'big'); assert len(raw) <= 0x400000
k = 1 << 20 if len(raw) <= 1 << 20 else 2 << 20
if len(raw) <= k:                               # small ones are there again behind themselves (not at $C00000, where the menu is)
    for a in range(k, 0x400000, k): b[a:a + k] = b[:k]
s = (P / 'build/start.bin').read_bytes(); m = (P / 'build/menu.img').read_bytes(); b[0x400000:0x400000 + len(s)] = s; b[0x4C0000:0x4C0000 + len(m)] = m; b[0x404:0x408] = bytes.fromhex('00C00000'); b[0x5FF040:0x5FF048] = bytes([0] * 7 + [4])
t = O / (tag + '.j64'); t.write_bytes(b); res = []
for at in (0, 200, 213):
    p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(t if at else f), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
    def do(c):
        p.stdin.write(c + '\n'); p.stdin.flush(); r = json.loads(p.stdout.readline()); assert r['ok'], (c[:60], str(r)[:200]); return r
    try:
        if at:
            do(f'run {at}'); do('write 2018 4E754E75'); do(f'write 1FFF00 00000000{e:08X}'); do('set 68k a7=1FFF00'); do(f"set 68k pc={sy['start_cart']:X}"); do('run 105')
        lit, sums = [], set()
        for k in range(12):
            if k < 7: do('run 143')
            else:
                do('pad b'); do('run 6'); do('pad none'); do('run 154')
            q = O / f'{tag}_{at}_{k:02d}.png'; do(f'shot {q}'); im = Image.open(q).convert('RGB'); g = im.convert('L').histogram(); lit.append(100 * sum(g[25:]) // sum(g)); sums.add(zlib.crc32(im.tobytes()))
        r = do('regs 68k'); res.append((at, lit, len(sums), r['pc']))
    except Exception as x: res.append((at, 'ERROR', str(x)[:200]))
    p.kill()
t.unlink(); print(json.dumps([tag, res]))
