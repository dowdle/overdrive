#!/usr/bin/env python3
"""tools/nokeytest.py GDBIOS_DIR IMAGE FILE NR: as hookcheck.py, but the game is started with C: nothing of the hotkey may be written but entries that go straight to the game's routine."""
import sys, struct
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; sys.argv[5:] = ['start']
src = (P_ / 'tools/importtest.py').read_text().replace("Path(__file__).resolve().parent.parent; f, nr", "P_; f, nr").replace("tag = f'{nr}{how}'", "tag = f'{nr}{how}n'")
exec(src[:src.index("do('pad b'); a = n\nwhile True")]); inner = do; got = {}; CL = f"{M['copy_longs']:06X}"; done = False
def do(c):
    global done
    r = inner(c)
    if c.startswith('run ') and r['pc']['68k'] == CL:
        z = int(inner('regs 68k')['regs']['a7'], 16) & 0xffffff; to, fr, k = struct.unpack('>3I', bytes.fromhex(inner(f'mem {z + 4:X} 12')['hex']))
        got[to] = bytes.fromhex(inner(f'mem {fr:X} {min(256, k * 4)}')['hex']); done |= to == 0xDFF040; inner('step 68k 1')
    return r
inner('break 68k ' + CL); do('pad c'); a = n
while not done: run(1); assert n - a < 900, [hex(k) for k in got]
t = got[0xDFC000]; assert all(t[i:i + 2] == b'\x2f\x3c' and t[i + 6:i + 8] == b'\x4e\x75' for i in range(0, 96, 12)), t.hex(); assert not any(t[96:]); assert not any(0x800000 < k < 0xDFC000 and k != 0xDF8000 for k in got), [hex(k) for k in got]
assert got[0xDFF040] == bytes(7) + b'\4' + bytes(4); inner('clear'); inner('pad none'); inner('run 700'); inner(f'shot {P_}/build/shots/nokey_{nr}.png'); v = inner('mem 100 4')['hex']; print('fine, vector', v, 'to', t[2:6].hex()); inner('quit')
