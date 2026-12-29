#!/usr/bin/env python3
"""tools/patchtest.py GDBIOS_DIR IMAGE FILE NAME LINE [HOW]: a game with a patch. IMAGE has the original NAME...; FILE is what the patch must make of it (tools/patchmake.py). LINE: which line of known.h
must be found after loading (0 = first), so the bytes are right. HOW: start (default) also starts it; hooks: compares what is written for the hotkey with the file CHANGED (hotkeytest.py), the last argument; wrong: the original is another one; broken: the patch file cannot be read; regular: without the patch."""
import re, struct, sys
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; want, line = sys.argv[4], int(sys.argv[5]); how_ = sys.argv[6] if len(sys.argv) > 6 else 'start'; changed = sys.argv[-1]; sys.argv[4:] = ['0', 'start']
s = (P_ / 'tools/rowtest.py').read_text(); s = s[s.index("s = (P_"):].replace("; exec(s)", "").replace("'row' + want[:4]", "'pat' + want[:4] + how_ + Path(sys.argv[2]).stem[:4]"); exec(s)
if Path(sys.argv[3]).stat().st_size > 0x400000: s = s.replace("b[0x400000:0x400000 + len(s)]", "b[0x410000:0x410000 + len(s)]").replace("'00C00000'", "'00C10000'")          # the game needs that place itself
s = s.replace("key('b', 5); a = n", """key('b', 20); assert num(M['mode']) == 11, num(M['mode']); shot('ask'); key('a', 20); assert num(M['mode']) == 1; key('b', 20)
if how_ != 'regular': key('down', 20); assert num(M['with_patch']) == 1; shot('ask2')
key('b', 5); a = n""", 1)
s = s.replace("run(20); shot('loaded')", """run(20); shot('loaded'); r_ = num(M['result']); f_ = num(M['found'])
if how_ in ('wrong', 'broken'): assert r_ == {'wrong': 7, 'broken': 8}[how_], r_; key('a', 160); assert num(M['mode']) == 1 and num(M['with_patch']) == 0; shot('back'); print('fine: result', r_); do('quit'); sys.exit()
assert r_ == 1 and f_ == M['known'] + 36 * line, (r_, (f_ - M['known']) / 36); print('the right bytes: line', line)
run(20); shot('loaded')""", 1)
if how_ == 'hooks':
    src = s; h = (P_ / 'tools/hookcheck.py').read_text(); a = h.index('P_ = Path('); b = h.index('exec(src[:'); c = h.index('; inner = do')
    x = Path(changed).read_bytes(); exec(src[:src.index("do('pad b'); a = n\nfor frames")]); exec(h[c + 2:]); sys.exit()
exec(s)
