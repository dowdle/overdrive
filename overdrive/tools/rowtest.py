#!/usr/bin/env python3
"""tools/rowtest.py GDBIOS_DIR IMAGE FILE NAME: as importtest.py start, but the game (its name begins with NAME) is chosen in the row of the menu, not in the list."""
import sys
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; want = sys.argv[4]; sys.argv[4:] = ['0', 'start']
s = (P_ / 'tools/importtest.py').read_text().replace("Path(__file__).resolve().parent.parent; f, nr", "P_; f, nr").replace("tag = f'{nr}{how}'", "tag = 'row' + want[:4]")
a = s.index("key('option', 40)"); b_ = s.index("for _ in range(nr)"); s = s[:a] + """
for _ in range(90):
    if num(M['chosen']) >= 3 and mem(0x158004 + (num(M['chosen']) - 3) * 62, 40).startswith(want.encode()): break
    key('right', 14)
else: raise SystemExit('not found')
shot('row')
""" + s[b_:].replace("do('pad b'); a = n\n", "do('pad b'); a = n\nfor frames in range(26): run(6); shot(f'f{frames:02}')\n", 1); exec(s)
