#!/usr/bin/env python3
"""tools/mantest.py GDBIOS_DIR IMAGE FOLDER read|move|odd: the viewer for manuals (pictures build/shots/mv_*.png). IMAGE has the .MAN files of FOLDER on it: what is on the
screen is compared with the file, unpacked here. odd: a damaged file, a manual without an overlay, one that is found by the known name."""
import struct, sys
from pathlib import Path
import numpy as np
P_ = Path(__file__).resolve().parent.parent; how = sys.argv[4]; F = Path(sys.argv[3]); sys.argv[3] = 'swarm'
src = (P_ / 'tools/cardtest.py').read_text(); src = src[:src.index("if how == 'all'")].replace("Path(__file__).resolve().parent.parent; how = sys.argv[3]; sys.argv[3] = 'swarm'", "P_").replace("shots/cm_", "shots/mv_").replace("card_cm", "card_mv").replace("if how == 'back':", "if 0:"); exec(src)
def lines(b, page, large):
    at, size, w, h, bits, _ = struct.unpack('>IIHHHH', b[8 + page * 32 + large * 16:24 + page * 32 + large * 16]); d = b[at:at + size]; n = 16 if bits == 4 else 256; pal = struct.unpack(f'>{n}H', d[:n * 2]); out = []
    for y in range(h):
        p = int.from_bytes(d[n * 2 + y * 4:n * 2 + y * 4 + 4], 'big'); l = []
        while len(l) < w:
            c = d[p]; p += 1
            if bits == 4:
                if c >= 240: l += [d[p] >> 4] * ((c & 15) * 16 + (d[p] & 15) + 3); p += 1
                else: l += [c >> 4, c & 15]
            elif c == 255: l += [d[p + 1]] * d[p]; p += 2
            else: l.append(c)
        out.append([pal[c] for c in l[:w]])
    return np.array(out)
def screen(): b = num(M['back']) ^ 1; a = 0x100000 + b * 153600; return np.frombuffer(b''.join(mem(a + i * 2560, 2560) for i in range(60)), '>u2').reshape(240, 320)
def same(b):                             # the lines without the sign for the page
    want = lines(b, num(M['man_page']), num(M['man_large'])); s = screen(); x, y = num(M['man_x']), num(M['man_y']); h, w = want.shape; x0 = (320 - w) // 2 if w < 320 else max(0, -x); sx = max(0, x); bad = 0
    for r in range(0, 208, 7):
        if 0 <= y + r < h: q = want[y + r][sx:sx + 320 - x0]; bad += not np.array_equal(q, s[r][x0:x0 + len(q)])
    return bad == 0
def wait_page():
    a = n; run(4)
    while num(M['mode']) != 8: run(4); assert n - a < 900, num(M['mode'])
    run(12)
book = lambda s: (F / s).read_bytes()
if how == 'read':
    b = book('Doom (World).MAN'); go('Doom'); shot('menu'); key('a', 30); assert num(M['mode']) == 7; shot('sheet'); key('b', 0); wait_page(); N_ = num(M['man_pages']); print(N_, 'pages, the first in', num(M['man_fields']), 'fields'); shot('p0'); assert same(b); T_ = []
    for i in range(1, N_): key('right', 0); wait_page(); T_.append(num(M['man_fields'])); assert num(M['man_page']) == i and same(b), i; (i in (1, 5, 6)) and shot(f'p{i}')
    key('right', 20); assert num(M['man_page']) == N_ - 1; print('normal pages, fields:', min(T_), 'to', max(T_)); key('a', 30); assert num(M['mode']) == 7; key('a', 60); assert num(M['mode']) == 1; print('fine')
elif how == 'move':
    b = book('Doom (World).MAN'); go('Doom'); key('a', 30); key('b', 0); wait_page()
    for i in range(6): key('right', 0); wait_page()
    do('pad down'); a, k = n, num(M['back']); c = 0
    while num(M['man_y']) < 180: run(1); z = num(M['back']); c += z != k; k = z; assert n - a < 300
    do('pad none'); print('scrolling:', c, 'pictures in', n - a, 'fields'); run(130); assert same(b); shot('down'); do('pad down'); run(60); do('pad none'); run(20); low = num(M['man_y']); assert same(b) and num(M['man_page']) == 6; key('down', 0); wait_page(); assert num(M['man_page']) == 7 and num(M['man_y']) == -14
    key('up', 0); wait_page(); assert num(M['man_page']) == 6 and num(M['man_y']) == low, (num(M['man_y']), low); key('b', 0); wait_page(); assert num(M['man_large']) == 1 and same(b); print('large page in', num(M['man_fields']), 'fields'); shot('large'); do('pad right'); run(50); do('pad none'); run(20); assert same(b); shot('large_right'); do('pad up'); a = n; c = 0
    while num(M['man_y']) > 0: run(1); z = num(M['back']); c += z != k; k = z; assert n - a < 900
    do('pad none'); run(20); assert same(b); print('large, scrolling:', c, 'pictures in', n - a, 'fields'); key('c', 0); wait_page(); assert num(M['man_page']) == 7 and num(M['man_large']) == 1 and same(b); key('option', 0); wait_page(); assert num(M['man_page']) == 6; key('b', 0); wait_page(); assert num(M['man_large']) == 0 and same(b); key('a', 30); key('a', 60); assert num(M['mode']) == 1; print('fine')
elif how == 'odd':
    go('Cyber'); key('a', 30); key('b', 0); wait_page(); assert num(M['man_pages']) == 12; key('a', 30); key('a', 60); go('Another'); shot('odd_menu'); key('a', 60); assert num(M['mode']) == 7; key('b', 60); shot('bad'); assert num(M['mode']) == 10, num(M['mode']); key('a', 30); key('a', 60); assert num(M['mode']) == 1
    go('Battle'); key('a', 0); wait_page(); shot('only'); key('a', 60); assert num(M['mode']) == 1; print('fine')
elif how == 'match' or how[0] == 'n':           # which manual belongs to which game; nKofN: every N-th of them is opened and compared with its file
    cs = b''.join(mem(0x158000 + i * 3100, 3100) for i in range(5)); ps = b''.join(mem(0x184000 + i * 2900, 2900) for i in range(5)); low = lambda b: b.split(b'\0')[0].decode('latin1').rsplit('.', 1)[0].lower(); text_ = lambda b: b.split(b'\0')[0].decode('latin1')
    games_ = [(text_(cs[i * 62 + 4:]), cs[i * 62 + 60]) for i in range(num(M['carts_n']))]; books_ = [(text_(ps[i * 58:]), ps[i * 58 + 57]) for i in range(num(M['pics_n'])) if ps[i * 58 + 56] == 3]; used = set(); jobs = []
    for i, (g, l) in enumerate(games_):
        f = next((q for q, _ in books_ if q.rsplit('.', 1)[0].lower() == g.rsplit('.', 1)[0].lower()), None) or next((q for q, every_ in books_ if l != 255 and every_ == l), None)
        if f: used.add(f); jobs.append((i, g, f))
        elif how == 'match': print('no manual:', g)
    if how == 'match': print('not used:', sorted(q for q, _ in books_ if q not in used)); print(len(games_), 'games,', len(books_), 'manuals,', len(jobs), 'matched')
    else:
        part_, every_ = map(int, how[1:].split('of')); took = []
        for i, g, f in jobs[part_::every_]:
            while num(M['chosen']) != i + 3:
                d = (i + 3 - num(M['chosen'])) % (len(games_) + 3); key('right' if d <= (len(games_) + 3) / 2 else 'left', 12)
            run(10); key('a', 30)
            if num(M['mode']) == 7: key('b', 0)
            wait_page(); b = book(f); took.append(num(M['man_fields'])); assert num(M['man_pages']) == struct.unpack('>H', b[4:6])[0] and same(b), f
            key('b', 0); wait_page(); took.append(num(M['man_fields'])); assert same(b), f; key('b', 0); wait_page(); key('a', 30)
            if num(M['mode']) == 7: key('a', 30)
            assert num(M['mode']) == 1, (g, num(M['mode']))
        print(len(jobs[part_::every_]), 'manuals opened, fields', min(took), 'to', max(took)); print('fine')
card.close(); do('quit')
