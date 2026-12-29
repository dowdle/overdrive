#!/usr/bin/env python3
"""tools/chipswap.py GDBIOS_DIR IMAGE FILE NR DIR: does a game from the card get a save chip of its own? All in one run of the emulator (jagrun --agent does not
write its --eeprom file). At the first instruction of the game, OverDrive is started again instead (as the hotkey does) and the chip is read when it asks for its
file: 1 the chip is empty for a new game; then its copy in memory is changed, as if the game had saved; 2 started once more: OverDrive has its own words back;
3 the game loaded again: its words are back."""
import random, subprocess, sys
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; NR_ = sys.argv[4]; OUT = Path(sys.argv[5]); OUT.mkdir(exist_ok=True); EEP = OUT / f'c{NR_}.eep'
rnd = random.Random(int(NR_)); ours = bytes(rnd.randrange(256) for _ in range(128)); game = bytes(rnd.randrange(256) for _ in range(128)); EEP.write_bytes(ours); FILE = Path(sys.argv[3]).stem
src = (P_ / 'tools/importtest.py').read_text().replace("Path(__file__).resolve().parent.parent; f, nr", "P_; f, nr")
sys.argv[5:] = ['start', str(EEP)]; exec(src[:src.index("while num(M['mode']) != 1")])
def chip():                              # OverDrive starts: what is in the chip when it asks for its file?
    do(f"until 68k {M['save_load']:X} 600"); return mem(M['jc_eepc'], 128)
inner = do
def do(c):                               # run() of mistertest.py goes on after a breakpoint: note that it was there, and stay there
    global there
    if c.startswith('run ') and there: return {'ok': True, 'fields_run': int(c[4:])}
    r = inner(c)
    if c.startswith('run ') and isinstance(r.get('pc'), dict) and r['pc'].get('68k') == '802000': there = True
    return r
there = False
def eep():                               # the table the program reads, 64 longs: jc_eep_load begins with movem, lea jc_eepc,a2, lea jc_eep,a.
    t = [l['text'] for l in do(f"dis 68k {M['jc_eep_load']:X} 8")['lines']]; a = [int(re.search(r'\$([0-9a-fA-F]+)', x)[1], 16) for x in t if x.startswith('lea') and '$' in x]
    a = [x for x in a if x != M['jc_eepc'] and x < 0x200000]; assert len(a) == 1, t; return a[0]
def menu_():
    a = n
    while num(M['mode']) != 1: run(10); assert n - a < 1500
    run(60); assert num(M['card']) == 1
def load():
    global n, there
    key('option', 40); assert num(M['mode']) == 2, num(M['mode'])
    for _ in range(nr): key('down')
    put(M['no_check'], b'\0\0\0\1'); key('b', 5); a = n
    while num(M['mode']) != 3: run(20); assert n - a < 9000
    run(20); assert num(M['result']) == 1; do('pad b')
    do('break 68k 802000'); a = n
    while not there: run(1); assert n - a < 900
    there = False; do('break 68k 802000'); do('pad none')
def again():                             # the card's code back to its place, as hotkey.s does
    put(W, bytes(4096)); put(W + 0x40, moved('gdext.bin')); put(0x2000, moved('gdbios.bin')); put(W + 0x1C, b'\0\x04')
    put(0x3FE0, b'GDOK' + bytes((1, 0x13, 0, 0)) + bytes.fromhex('4B454550')); do('set 68k pc=C00000')
first = chip(); print(FILE, '0: the chip at the start is ours', first == ours); menu_()
load(); again(); a = chip(); print(FILE, '1: empty for a new game', a == b'\xff' * 128, a[:8].hex())
put(M['jc_eepc'], game); put(eep(), b''.join(b'\0\0' + game[i:i + 2] for i in range(0, 128, 2))); menu_(); again(); a = chip(); print(FILE, '2: ours is back', a == ours, a[:8].hex()); card.flush(); print(FILE, '   its words on the card', game in C.read_bytes()); menu_()
load(); again(); a = chip(); print(FILE, '3: the game has its words', a == game, a[:8].hex()); menu_(); do('quit'); card.close()
print(subprocess.run(['fsck.fat', '-n', str(C)], capture_output=True, text=True).stdout.splitlines()[-1], '|', [l for l in subprocess.run(['mdir', '-i', str(C), '::/'], capture_output=True, text=True).stdout.splitlines() if 'SAV' in l])
