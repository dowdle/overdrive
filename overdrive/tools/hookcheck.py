#!/usr/bin/env python3
"""tools/hookcheck.py GDBIOS_DIR IMAGE FILE NR CHANGED: what import.h writes for the hotkey just before the start (copy_longs in hotkey_ready()), compared with
CHANGED, the file that hotkeytest.py made and tried (the emulator cannot write behind the cartridge)."""
import re, sys, struct
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; x = Path(sys.argv[5]).read_bytes(); sys.argv[5:] = ['start']
src = (P_ / 'tools/importtest.py').read_text().replace("Path(__file__).resolve().parent.parent; f, nr", "P_; f, nr").replace("tag = f'{nr}{how}'", "tag = f'{nr}{how}h'")
exec(src[:src.index("do('pad b'); a = n\nwhile True")]); inner = do; got = {}; CL = f"{M['copy_longs']:06X}"; done = False
def do(c):
    global done
    r = inner(c)
    if c.startswith('run ') and r['pc']['68k'] == CL:
        z = int(inner('regs 68k')['regs']['a7'], 16) & 0xffffff; to, fr, k = struct.unpack('>3I', bytes.fromhex(inner(f'mem {z + 4:X} 12')['hex']))
        got[to] = b''.join(bytes.fromhex(inner(f'mem {fr + i:X} {min(256, k * 4 - i)}')['hex']) for i in range(0, k * 4, 256)); done |= to == 0xDFF040; inner('step 68k 1')
    return r
inner('break 68k ' + CL); do('pad b'); a = n
while not done: run(1); assert n - a < 900, [hex(k) for k in got]
patched = got.get(0xDFF040, b'')[8:] == bytes.fromhex('00DFD000'); bad = 0; hk_jump = not patched and any(0x800000 < k < 0xDFC000 and k != 0xDF8000 for k in got)
SIZE = int(re.search(r'LABEL_SIZE (\d+)', (P_ / 'card_labels.h').read_text())[1]); LB = (P_ / 'build/labels.bin').read_bytes()
for to, d in got.items():
    if to < 0x800000: continue        # labels in memory
    if to == 0xDF8000: ok = len(d) == SIZE and any(d == LB[i:i + SIZE] for i in range(0, len(LB), SIZE)); print('DF8000 the label', 'same' if ok else 'DIFFERENT'); bad += not ok; continue
    if to == 0xDFE000 or to == 0xDFF000: print(f'{to:06X}', len(d), 'the GameDrive\'s code and notes', d[:12].hex()); continue
    w = bytes(4) + b'\0\0\0\4' + (bytes.fromhex('00DFD000') if patched else bytes(4)) if to == 0xDFF040 else x[to - 0x800000:][:len(d)] if to >= 0xDFC000 else x[to & 0xFFFFF:][:len(d)]
    if to < 0xDFC000 and patched:         # one word of hooks.h: the other half is what the emulator has there (no banks)
        at = [k for k in range(to & 0xFFFFF, len(x) - 0x200000, 0x100000) if d[:2] == x[k:k + 2] or d[2:] == x[k + 2:k + 4]]; print(f'{to:06X}', d.hex(), 'in the file', [hex(k) for k in at]); bad += not at; continue
    if to == 0xDFF020: w = bytes.fromhex('00802000')               # the test's menu lies elsewhere
    if to == 0xDFC000: d = b''.join(d[i:i + 12] if i >= 96 or w[i:i + 12] != b'\xff' * 12 else b'\xff' * 12 for i in range(0, len(d), 12)); d = d if hk_jump else d[:96] + w[96:]          # unused entries
    if to == 0xDFD000: k = (P_ / 'build/hooks.bin').stat().st_size; d = d[:k]; w = w[:k]          # the rest fills up a long
    print(f'{to:06X}', len(d), 'same' if d == w else 'DIFFERENT ' + d[:48].hex() + ' / ' + w[:48].hex()); bad += d != w
do('quit'); print('fine' if not bad else 'BAD')
