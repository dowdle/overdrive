#!/usr/bin/env python3
"""tools/helpcard.py GDBIOS_DIR IMAGE FILE: the help opened from the list of the card, and back: same line, and a file can still be loaded."""
import sys
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; sys.argv[4:] = ['1', 'help']
src = (P_ / 'tools/importtest.py').read_text().replace("Path(__file__).resolve().parent.parent; f, nr", "P_; f, nr")
exec(src[:src.index("if how == 'start': put")])
at = num(M['line_at']); shot('list1'); key('c', 20); assert num(M['mode']) == 5; shot('help'); key('right'); key('left'); key('a', 20)
assert (num(M['mode']), num(M['line_at'])) == (2, at), (num(M['mode']), num(M['line_at'])); shot('list2')
key('a', 40); assert num(M['mode']) == 1; shot('menu'); key('c', 20); key('b'); key('a'); key('a', 40); assert num(M['mode']) == 1; key('option', 40); assert num(M['mode']) == 2; print('fine'); do('quit')
