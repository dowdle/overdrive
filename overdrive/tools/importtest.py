#!/usr/bin/env python3
"""tools/importtest.py GDBIOS_DIR IMAGE FILE NR start|check: the card page of the menu, as mistertest.py. FILE is the cartridge (up to 4 MB) that is entry NR of
the list. The emulator has no memory banks, so the test cartridge is FILE itself with the menu behind it at $C00000; `start [EEPROM]` leaves out the comparison
with the memory and starts the game, `check` must find that the memory did not take the file."""
import sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; f, nr, how = Path(sys.argv[3]), int(sys.argv[4]), sys.argv[5]; tag = f'{nr}{how}'
b = bytearray(f.read_bytes().ljust(0x600000, b'\xff')); k = f.stat().st_size
if k <= 0x200000:                              # what the memory windows do on the GameDrive
    for a in range(k, 0x400000, k): b[a:a + k] = b[:k]
b[0x5FF040:0x5FF048] = bytes([0] * 7 + [4]); s = (P / 'build/start.bin').read_bytes(); m = (P / 'build/menu.img').read_bytes()
b[0x400000:0x400000 + len(s)] = s; b[0x4C0000:0x4C0000 + len(m)] = m; b[0x404:0x408] = bytes.fromhex('00C00000'); l = (P / 'build/labels.bin').read_bytes(); b[0x560000:0x560000 + len(l)] = l; T_ = P / f'build/import_{tag}.j64'; T_.write_bytes(b)
src = (P / 'tools/mistertest.py').read_text(); src = src[:src.index('start = (P /')].replace("str(P / 'build/overdrive.j64')", 'str(T_)').replace("card_{what}", "card_{tag}").replace("Path(__file__).resolve().parent.parent", "P")
eep = sys.argv[6] if len(sys.argv) > 6 else ''; tag += Path(eep).stem
if eep: src = src.replace("'--agent']", "'--agent', '--eeprom', eep]")
src = src.replace("card_{tag}", "card_" + tag); sys.argv[3] = 'swarm'; exec(src)
def shot(x): do(f'shot {P}/build/shots/imp{tag}_{x}.png')
while num(M['mode']) != 1: run(10); assert n < 900
run(20); assert num(M['card']) == 1
key('option', 40); assert num(M['mode']) == 2, num(M['mode']); print(num(M['lines_n']), 'lines'); shot('list')
for _ in range(nr): key('down')
if how == 'start': put(M['no_check'], b'\0\0\0\1')
key('b', 5); a = n
while num(M['mode']) != 3:
    run(20); assert n - a < 9000, 'does not end'
    if how == 'start' and num(M['mode']) == 6 and n - a > 700 and not globals().get('half'): half = shot('loading')
run(20); shot('loaded'); print('hooks', num(M['hooks']), 'result', num(M['result']), 'load_time', num(M['load_time']), 'fields', reads, 'sectors', round(time.time() - T), 's', flush=True)
if how == 'check': assert num(M['result']) == 3; key('a', 130); assert num(M['mode']) == 1; shot('back'); print('back in the menu'); do('quit'); sys.exit()
assert num(M['result']) == 1; do('pad b'); a = n
while True:                             # it runs when the 68000 is in the cartridge, below the test's menu
    run(5); q = do('regs 68k'); assert n - a < 900, ('the game does not start', q)
    if 0x802000 <= int(q['pc'], 16) < 0xC00000: break
do('pad none'); print('started after', n - a, 'fields')
do('clear')                           # the game uses that memory itself
for i in range(4): do('run 300'); shot(f'game{i}')
card.close(); do('quit'); print(subprocess.run(['mdir', '-i', str(C), '::/'], capture_output=True, text=True).stdout.split('Directory')[1], round(time.time() - T), 's')
