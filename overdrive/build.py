#!/usr/bin/env python3
"""python3 build.py -> build/overdrive.j64: the menu and the three games in one cartridge. Build the games first (their build.py).
The games are loaded to memory and run there, as in their own cartridges, so each needs only a place for its program. JagJongg reads
its tile pictures and other extras from fixed addresses: it keeps the places it has in its own cartridge.
  $800000 boot block   $802000 start.s, loads the menu   $802400 JagJongg   $A00000 JagJongg's extras   the others and the menu: PLACES"""
import os, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent; B = P / 'build'; T = Path(os.environ.get('JAGTOOLS', P.parent / 'sdk/jaguar-tools')).resolve(); B.mkdir(exist_ok=True)
env = {**os.environ, 'JAGTOOLS': str(T), 'JAGC_NOXIDX': '1', 'JAGCC': str(P / 'tools/jagcc')}
sys.path.insert(0, str(T / 'tools')); sys.dont_write_bytecode = True
import cofcart
J = P.parent
GAMES = [('jagjongg', J / 'jagmahjongg/build/jagjongg.cof', 'JagJongg', 'Mahjongg solitaire: clear the board pair by pair'),
         ('fourwinds', J / 'fourwinds/build/fourwinds.cof', 'JagJongg: Four Winds', 'Mahjong for four, with lessons for beginners'),
         ('jagswarm', J / 'jagswarm/build/jagswarm.cof', 'JagSwarm', 'Shoot the hive, win your ship back, fly two')]
PLACES = {'jagjongg': 0x802400, 'fourwinds': 0x900000, 'extras': 0xA00000, 'jagswarm': 0xC00000, 'menu': 0xCC0000, 'overlays': 0x9A8000, 'labels': 0xD60000, 'pw_top': 0xBD4000}
VERSION = 'Version 1.0.2'; LOG = 0     # LOG = 1: test versions with log.h
# on the title screen and in the help
SIZE = 0x600000                                          # all that a Jaguar sees of a cartridge at once
def py(*a): subprocess.run([sys.executable, '-W', 'ignore', *map(str, a)], cwd=P, env=env, check=True)
def program(cof):                                        # as cofcart.make_cart
    entry, start, img, bss, n = cofcart.read_cof(cof); img += bytes(-len(img) % 4)
    if bss and bss < start + len(img): cut = start + len(img) - bss; bss += cut; n = max(0, n - cut)
    return img, (start, len(img) // 4, bss, max(1, (n + 3) // 4), entry)

parts = []; h = ['/* made by build.py */', f'#define GAMES {len(GAMES)}', 'static const uint32_t game_at[GAMES][6] = {']
for key, cof, _, _ in GAMES:
    img, v = program(cof); (B / f'{key}.img').write_bytes(img); parts.append((PLACES[key], B / f'{key}.img')); h.append('    { ' + ', '.join(f'0x{x:X}u' for x in (PLACES[key], *v)) + ' },')
h[-1] = h[-1][:-1] + ' };'
h.append('static const char *const game_name[GAMES] = { ' + ', '.join(f'"{g[2]}"' for g in GAMES) + ' };')
h.append('static const char *const game_text[GAMES] = {\n    ' + ',\n    '.join(f'"{g[3]}"' for g in GAMES) + ' };')
h.append(f'#define LABELS_AT 0x{PLACES["labels"]:X}u\n#define OVERLAYS_AT 0x{PLACES["overlays"]:X}u\n#define PW_TOP_AT 0x{PLACES["pw_top"]:X}u'); h.append(f'#define VERSION "{VERSION}"' + ('\n#define LOG 1' if LOG else ''))
(P / 'games.h').write_text('\n'.join(h) + '\n')
parts += [(PLACES[k], B / f'{k}.bin') for k in ('labels', 'overlays', 'pw_top')]; parts.append((PLACES['extras'], J / 'jagmahjongg/build/extras.bin'))
py('tools/mkhelp.py', VERSION); py('tools/mkart.py'); py('tools/labels.py'); py('tools/overlays.py'); py('tools/mkpower.py'); py('tools/mksnd.py'); py('tools/mkmusic.py'); py('tools/mod2jc.py', B / 'song.mod', '-o', B / 'song.jc', '--name', 'song')
for n in ('hotkey', 'hooks'):
    r = subprocess.run([cofcart.tool('jagasm', 'JAGASM'), '-fr', '-4', '-o', str(B / f'{n}.bin'), str(P / f'{n}.s')], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stdout + r.stderr)
py(T / 'tools/cbuild.py', *(P / f for f in ('main.c', 'mouse.c', 'tools/fakecard.c' if os.environ.get('FAKE_CARD') else 'gamedrive.c', 'gdcall.s', 'save.c', 'import.s', 'launch.s', 'pictures.s', 'sounds.s', 'power_art.s', 'patches.s', 'gfx.jc')), '--out', B, '--name', 'menu')
py('tools/ccrcheck.py', *sorted(B.glob('*.s')))
img, (start, longs, bss, n, entry) = program(B / 'menu.cof'); (B / 'menu.img').write_bytes(img); parts.append((PLACES['menu'], B / 'menu.img'))
if bss + n * 4 > 0xFF000: sys.exit('ERROR: the menu would run into the screen at $100000')
r = subprocess.run([cofcart.tool('jagasm', 'JAGASM'), '-fr', '-4', f'-dIMGSRC=${PLACES["menu"]:X}', f'-dRUNADDR=${start:X}', f'-dIMGLONGS={longs}', f'-dBSSADDR=${bss:X}', f'-dBSSLONGS={n}', f'-dENTRY=${entry:X}',
                    '-o', str(B / 'start.bin'), str(P / 'start.s')], capture_output=True, text=True)
if r.returncode: sys.exit(r.stdout + r.stderr)
code = (B / 'start.bin').read_bytes(); assert len(code) <= 0x3F0
(B / 'start.bin').write_bytes(code.ljust(0x3F0, b'\0') + b'COLL' + bytes((0, 0, 0, 1)) + bytes(8))
parts.append((0x802000, B / 'start.bin')); parts.sort(); cmd = [cofcart.tool('jagcart', 'JAGCART'), '--size', hex(SIZE), '--boot']
for i, (at, f) in enumerate(parts):
    end = parts[i + 1][0] if i + 1 < len(parts) else 0x800000 + SIZE; n = f.stat().st_size
    if at + n > end: sys.exit(f'ERROR: {f.name} is too large for its place')
    print(f'${at:X} {f.name:16} {n // 1024 + 1:5} KB, {(end - at - n) // 1024} KB free behind it'); cmd += ['--put', hex(at), str(f)]
subprocess.run(cmd + ['-o', str(B / 'overdrive.j64')], check=True)
