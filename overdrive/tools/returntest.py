#!/usr/bin/env python3
"""tools/returntest.py GDBIOS_DIR IMAGE card|own|bad|gone|built|patched: the cartridge comes out of the console when a game comes back (pictures build/shots/rt_*.png).
The emulator has no banks: the label that the game would have behind it is put into the test's cartridge, what the hotkey keeps at $3FF0 is written. bad: the label is
not there any more; gone: the game is not on the card any more; built: Four Winds played from the menu, and back; own: a label from the card (IMAGE of cardtest.py); patched: Tempest 2026 made from Tempest 2000 (IMAGE of patchtest.py)."""
import sys, re, struct
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; how = sys.argv[3]; sys.argv[3] = 'winds'
src = (P_ / 'tools/mistertest.py').read_text(); src = src[:src.index('def enter()')].replace("card_{what}", "card_rt" + how).replace("Path(__file__).resolve().parent.parent", "P_")
name = {'card': b'Doom (World).j64', 'own': b'Zoop (USA, Europe).j64', 'bad': b'Worms (USA, Europe).j64', 'gone': b'Nothing.j64', 'patched': b'Tempest 2000 (World).j64'}.get(how); SIZE = int(re.search(r'LABEL_SIZE (\d+)', (P_ / 'card_labels.h').read_text())[1])
if name:
    b = bytearray((P_ / 'build/overdrive.j64').read_bytes()); names = re.findall(r'^    "(.*?)"[, ]', (P_ / 'card_labels.h').read_text(), re.M); i = names.index('Zool 2' if how == 'own' else 'Tempest 2026' if how == 'patched' else name.decode().split(' (')[0]) if how != 'gone' else 5
    l = (P_ / 'build/labels.bin').read_bytes()[i * SIZE:(i + 1) * SIZE]; b[0x5F8000:0x5F8000 + SIZE] = l; T_ = P_ / f'build/rt_{how}.j64'; T_.write_bytes(b); src = src.replace("str(P / 'build/overdrive.j64')", "str(T_)")
exec(src); seen_ = [0]
def shot(x): do(f'shot {P_}/build/shots/rt_{how}_{x}.png')
def step(): return num(M['step_'])
def text(i): return mem(0x158004 + i * 62, 42).split(b'\0')[0]
def watch_out(limit):
    seen = []; a = n
    while num(M['mode']) != 1:
        run(2); s = step(); k_ = n // 10
        if k_ != seen_[0]: seen_[0] = k_; shot(f's{(n - a) // 10:03}')
        assert n - a < limit, ('no menu', s)
        if not seen or seen[-1] != s: seen.append(s); shot(f'{len(seen):02}_{s}')
    run(5); shot('end'); return seen
if name:
    v = 7
    for ch in name: v = (v * 31 + ch) & 0xffffffff
    s = 0
    for x in struct.unpack(f'>{SIZE // 4}I', l): s = ((s << 1 | s >> 31) + x) & 0xffffffff
    M_ = M; A = 0; k = do(f"regs 68k")
    put(0x3FF0, struct.pack('>4I', 0x57323036, (v | 0x80000000) ^ (0x40000000 if how == 'patched' else 0), s + (how == 'bad'), 0x504C4159)); seen = watch_out(1500); c = num(M['chosen'])
    if how == 'gone': assert c == 0
    else: assert text(c - 3) == name, text(c - 3)
    assert num(M['with_patch']) == 0
else:
    menu(); key('right', 20); key('b', 700); do('pad star+hash'); run(250); do('pad none'); seen = watch_out(1500); assert num(M['chosen']) == 1
moving = [x for x in seen if 0 <= x <= 10]; moving = moving[1:] if len(moving) > 1 and moving[0] == 0 else moving           # 0: before main() has set it
print(how, moving, 'mode after', n, 'fields'); want = list(range(10, -1, -1))
assert (0 in moving and set(moving) <= {0}) if how in ('bad', 'gone') and max(moving) == 0 else moving[-1] == 0 and all(a >= b for a, b in zip(moving, moving[1:])) and (how in ('bad', 'gone') or len(moving) >= 9), moving
assert num(0x3FFC) == 0; print('fine'); card.close(); do('quit')
