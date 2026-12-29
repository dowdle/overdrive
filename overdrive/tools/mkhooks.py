#!/usr/bin/env python3
"""tools/mkhooks.py [ROM folder]: hooks.h for import.h: what is changed in the memory (never in the file) of the games that need hooks.s. With the folder of the
games: also the sums of the files; without it they are taken from the hooks.h that is there. PATCHES is used by hotkeytest.py, too.
Each change: place in the file, the bytes there, the new bytes. A place where $100 is written gets $F4; T(n) is a jmp to entry n of hooks.s."""
import re, struct, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent
T = lambda n: '4EF9%08X' % (0xDFD000 + 4 * n)
V = lambda *at: [(a, '0100', '00F4') for a in at]
PATCHES = {
    'Barkley': V(0x20D2, 0x62330, 0x6596), 'Brett': V(0x20DE, 0x210E, 0x3985D6), 'Cybermorph': V(0x8CC8), 'NBA': V(0x260E), 'Pitfall': V(0x4BC0), 'Raiden': V(0x20F6) + [(0x2138, '50EC02C64EF8', T(14))],
    'White': V(0x3056), 'Zero': V(0x20BA, 0x2386, 0x282A, 0x4978, 0xE632, 0x11398),
    'Attack': [(0x201A, '610000064EF8', T(2))], 'Bubsy': [(0x2072, '46C04EF84000', T(3))], 'Evolution': [(0x2072, '46C04EF84000', T(12))],
    'Fever': [(0x235C, '49F9009AC988', T(4))], 'I-War': [(0x2070, '46C04EF87000', T(5))], 'Missile': [(0x207C, '66F24EF86000', T(6))],
    'Theme': [(0x218E, '504F4EF84000', T(7))], 'Zool': [(0x20C0, '41F90003A300', T(8))], 'Zoop': [(0x62C4, '70FF51C8FFFE', T(9))],
    'Super Burnout': 'every jsr $8000', 'Atari Karts': [(0x428E, '70094A9067FC', T(11))], 'Hyper': [(0x21F0, '41F90080228A', T(15))] }
def changes(name, raw):
    p = PATCHES[name]
    if isinstance(p, str): p = [(m.start(), '4EB900008000', '4EB9%08X' % (0xDFD000 + 40)) for m in re.finditer(rb'\x4e\xb9\x00\x00\x80\x00', raw) if not m.start() & 1]
    for a, old, new in p: assert raw[a:a + len(old) // 2].hex().upper() == old, (name, hex(a), raw[a:a + 6].hex())
    return [(a + i, int(new[i * 2:i * 2 + 4], 16)) for a, old, new in p for i in range(0, len(new) // 2, 2) if old[i * 2:i * 2 + 4] != new[i * 2:i * 2 + 4]]
def total(raw):
    t = 0
    for x in struct.unpack(f'>{len(raw) // 4}I', raw): t = ((t << 1 | t >> 31) + x) & 0xffffffff
    return t
if __name__ == '__main__' and len(sys.argv) > 1:
    words = []; games = []
    for name in PATCHES:
        f = sorted(Path(sys.argv[1]).glob(name + '*'))[0]; raw = f.read_bytes(); c = changes(name, raw); games.append((total(raw), len(words), len(c), f.stem.split(' (')[0])); words += c
    (P / 'hooks.h').write_text('/* made by tools/mkhooks.py: games that need hooks.s for the hotkey: sum of the file, first change, how many */\n'
        'static const uint32_t patched[][3] = {\n' + ''.join('    { 0x%08Xu, %d, %d },    /* %s */\n' % g for g in games) + '    { 0, 0, 0 } };\n'
        '/* place in the file, the new word there (in memory only) */\nstatic const uint32_t patch[][2] = {\n    ' + ', '.join('{ 0x%X, 0x%04X }' % w for w in words) + ' };\n')
    print(len(games), 'games', len(words), 'words')
