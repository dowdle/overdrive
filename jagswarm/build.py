#!/usr/bin/env python3
"""python3 build.py -> build/jagswarm.j64 (cartridge) and build/jagswarm.cof. The Jaguar tools: JAGTOOLS or those of JagJongg next door"""
import os, subprocess, sys
from pathlib import Path
P = Path(__file__).resolve().parent; B = P / 'build'; T = Path(os.environ.get('JAGTOOLS', P.parent / 'sdk/jaguar-tools')).resolve()
B.mkdir(exist_ok=True)
env = {**os.environ, 'JAGTOOLS': str(T), 'JAGC_NOXIDX': '1', 'JAGCC': str(P.parent / 'overdrive/tools/jagcc')}          # a bug of jagc
def py(*a): subprocess.run([sys.executable, '-W', 'ignore', *map(str, a)], cwd=P, env=env, check=True)
py('tools/mkart.py'); py('tools/mksound.py'); py('tools/mkmusic.py')
py('tools/mod2jc.py', B / 'music.mod', '-o', B / 'song.jc', '--name', 'song')
J = P.parent / 'overdrive'; CARD = J / ('tools/fakecard.c' if os.environ.get('FAKE_CARD') else 'gamedrive.c')          # files on a GameDrive's card, for tests a pretended one
py(T / 'tools/cbuild.py', *(P / f for f in ('main.c', 'game.c', 'pictures.s', 'sounds.s', 'gfx.jc')), J / 'save.c', CARD, J / 'gdcall.s', '--out', B, '--name', 'jagswarm', '--cart')
# the program is loaded at $4000, the screen and the song lie from $100000: nothing warns when they meet
cof = (B / 'jagswarm.cof').read_bytes(); size = sum(int.from_bytes(cof[i:i + 4], 'big') for i in (24, 28, 32))   # text, data, bss
print(f'memory: {size // 1024} of {(0x100000 - 0x4000) // 1024} KB used below the screen')
if 0x4000 + size > 0x100000 - 0x1000:
    (B / 'jagswarm.j64').unlink(); sys.exit('ERROR: the program is too large, it would run into the screen at $100000')
