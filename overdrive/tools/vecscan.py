#!/usr/bin/env python3
"""tools/vecscan.py ROM: who sets the 68000's interrupt vector ($100) in this cartridge? Runs it 700 fields in the emulator (B now and then), one JSON line."""
import json, re, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; f = Path(sys.argv[1]); raw = f.read_bytes()
p = subprocess.Popen([str(P.parent / 'sdk/jaguar-tools/bin/jagrun'), str(f), '--agent'], stdin=-1, stdout=-1, stderr=-3, text=True); p.stdout.readline()
def do(c): p.stdin.write(c + '\n'); p.stdin.flush(); return json.loads(p.stdout.readline())
do('watch 100 4 w'); n = 0; sites = {}; stops = 0
while n < 700 and stops < 60:
    r = do(f'run {min(100, 700 - n)}'); n += r.get('fields_run', 0)
    if r.get('stopped'):
        stops += 1; pc = int(r['stop_pc'], 16) if r.get('stop_pc') else 0; k = f"{r.get('cpu')}:{pc:06X}"
        if k not in sites:
            d = do(f'dis 68k {pc:X} 1').get('lines', [{}])[0].get('text', '') if r.get('cpu') == '68k' else ''
            sites[k] = [d, do(f'mem {pc:X} 10').get('hex'), 0]
        sites[k][2] += 1
do('clear'); do('step 68k 40'); v = do('mem 100 4')['hex']; inst = do(f'mem {int(v, 16) & 0xffffff:X} 16').get('hex')
q = do('regs 68k'); hits = {}
for n_, pat in (('immw', rb'\x21\xfc....\x01\x00'), ('imml', rb'\x23\xfc....\x00\x00\x01\x00'), ('regw', rb'\x21[\xc0-\xcf]\x01\x00'), ('regl', rb'\x23[\xc0-\xcf]\x00\x00\x01\x00')):
    hits[n_] = [f'{0x800000 + m.start():06X}' for m in re.finditer(pat, raw, re.S) if not m.start() & 1][:6]
print(json.dumps([f.stem.split(' (')[0], v, inst, sites, hits])); p.kill()
