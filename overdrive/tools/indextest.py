#!/usr/bin/env python3
"""tools/indextest.py GDBIOS_DIR IMAGE: the list of the card kept in /OVRDRIVE.LST. First start: the card is read. Again with the same card: from the file, the same games, labels and patches.
A game more in the root, or a file that is damaged: read again. Option in the list: read again. The list shows folders and games as before. Prints the sectors and fields it took."""
import sys, hashlib, subprocess, shutil
from pathlib import Path
P_ = Path(__file__).resolve().parent.parent; sys.argv[3:] = ['swarm']; tag = 'ix' + Path(sys.argv[2]).stem; img = P_ / f'build/{tag}.img'; shutil.copyfile(sys.argv[2], img)
base = (P_ / 'tools/mistertest.py').read_text(); base = base[:base.index('start = (P /')].replace("card_{what}", "card_" + tag).replace("Path(__file__).resolve().parent.parent", "P_").replace("Path(sys.argv[2])", "img")
def start(want, name, more=''):
    g = {'P_': P_, 'img': img}; exec(base, g); num, run, key, M = g['num'], g['run'], g['key'], g['M']
    def shot(x): g['do'](f'shot {P_}/build/shots/{tag}_{name}{x}.png')
    k = 0
    while num(M['mode']) != 1:
        run(3); k += 1
        if name == 'first' and k in (20, 40): shot(f'_{k}')
        assert g['n'] < 3000, 'no menu'
    assert num(M['index_used']) == want, (name, num(M['index_used'])); t = (g['n'], g['reads']); N = num(M['carts_n']); sizes = [(0x158000, N * 62), (0x15C800, 48 * 64)]; look = hashlib.md5(b''.join(b''.join(g['mem'](a + i, min(256, k - i)) for i in range(0, k, 256)) for a, k in sizes)).hexdigest()[:8]
    print(name, N, 'games', look, 'fields', t[0], 'sectors read', t[1], 'written', g['writes']); run(20); shot('')
    if more:
        text = lambda a, k: g['mem'](a, k).split(b'\0')[0].decode()
        lines = lambda: [text(0x190000 + i * 60 + 18, 42) + ('/' if g['mem'](0x190000 + i * 60 + 4, 1)[0] else '') for i in range(num(M['lines_n']))]
        key('option', 30); shot('_list'); root = lines(); print(' root', root); i = next(i for i, x in enumerate(root) if x.endswith('/') and x.startswith('Games'))
        for _ in range(i): key('down', 10)
        key('b', 30); shot('_folder'); sub = lines(); print(' ', len(sub), sub[:4]); key('a', 30); assert lines() == root
        key('option', 30); a = g['n']
        while num(M['mode']) != 2 or num(M['in_list']): run(5); assert g['n'] - a < 3000
        run(40); assert num(M['index_used']) == 2 and lines() == root; key('a', 60); assert num(M['mode']) == 1 and num(M['chosen']) == 0
    g['card'].close(); g['do']('quit'); shutil.copyfile(P_ / f'build/card_{tag}.img', img); return N, look
def mtools(*a): subprocess.run(a, check=True)
A = start(2, 'first'); assert start(1, 'again', 'list') == A; assert start(1, 'third') == A
one = P_ / f'build/{tag}.new'; one.write_bytes(b'\4\4\4\4' * 20000); mtools('mcopy', '-i', str(img), str(one), '::/Aaa new.j64'); B = start(2, 'more'); assert B[0] == A[0] + 1; assert start(1, 'more2') == B
mtools('mcopy', '-n', '-o', '-i', str(img), '::/OVRDRIVE.LST', str(one)); b = bytearray(one.read_bytes()); b[9000] ^= 1; one.write_bytes(b); mtools('mcopy', '-o', '-i', str(img), str(one), '::/OVRDRIVE.LST'); assert start(2, 'damaged') == B
for f in (img, one, P_ / f'build/card_{tag}.img'): f.unlink()
print('fine')
