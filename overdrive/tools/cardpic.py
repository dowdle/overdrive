#!/usr/bin/env python3
"""Pictures of your own for OverDrive's cartridges and overlays, made on a PC (needs Python with Pillow and numpy).
  python3 cardpic.py label   PICTURE "Game file name.j64"     -> "Game file name.LBL"
  python3 cardpic.py overlay PICTURE "Game file name.j64" [2] -> "Game file name.OVL", or "Game file name-2.OVL" for a second one, up to 9
Copy the result to the card, in any folder. A label is cut to 107 x 50 pixels, an overlay is made to fit 320 x 200."""
import struct, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
W, H, SW, SH = 107, 50, 64, 30
def colours(q, light=100):
    a = np.array((q.getpalette() + [0] * 765)[:765]).reshape(255, 3) * light // 100; v = a[:, 0] >> 3 << 11 | a[:, 2] >> 3 << 6 | a[:, 1] >> 2; v[v == 0] = 1; return np.concatenate([[0], v]).astype('>u2').tobytes()
def corners(w, h, r):
    m = Image.new('L', (w * 8, h * 8)); ImageDraw.Draw(m).rounded_rectangle((0, 0, w * 8 - 1, h * 16), r * 8, fill=255); return np.asarray(m.resize((w, h), Image.LANCZOS)) > 110
def label(im):
    k = max(W / im.width, H / im.height); w, h = im.width * k, im.height * k; big = im.resize((max(W, round(w)), max(H, round(h))), Image.LANCZOS); x, y = (big.width - W) // 2, (big.height - H) // 2; big = big.crop((x, y, x + W, y + H)).filter(ImageFilter.UnsharpMask(1, 60, 0))
    both = Image.new('RGB', (W, H + SH)); both.paste(big); both.paste(big.resize((SW, SH), Image.LANCZOS), (0, H)); q = both.quantize(255, Image.Quantize.MEDIANCUT, dither=0); a = np.asarray(q).astype(int) + 1
    return b'ODL1' + struct.pack('>HH', W, H) + colours(q) + colours(q, 72) + np.where(corners(W, H, 3), a[:H], 0).astype('u1').tobytes() + np.where(corners(SW, SH, 2), a[H:, :SW], 0).astype('u1').tobytes() + bytes(2)
def overlay(im):
    k = min(320 / im.width, 200 / im.height); im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS); q = im.quantize(255, Image.Quantize.MEDIANCUT); return b'ODO1' + struct.pack('>HH', *im.size) + colours(q) + (np.asarray(q).astype(int) + 1).astype('u1').tobytes()
if __name__ == '__main__':
    if len(sys.argv) not in (4, 5) or sys.argv[1] not in ('label', 'overlay'): sys.exit(__doc__)
    im = Image.open(sys.argv[2]).convert('RGBA'); ground = Image.new('RGBA', im.size, (0, 0, 0, 255)); ground.alpha_composite(im); im = ground.convert('RGB'); g = Path(sys.argv[3]).name; g = g[:-4] if g[-4:].lower() in ('.j64', '.jag', '.rom', '.bin') else g
    out = Path(g + ('.LBL' if sys.argv[1] == 'label' else ('-' + sys.argv[4] if len(sys.argv) == 5 else '') + '.OVL')); out.write_bytes((label if sys.argv[1] == 'label' else overlay)(im)); print('written:', out)
