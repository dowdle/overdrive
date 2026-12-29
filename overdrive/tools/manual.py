#!/usr/bin/env python3
"""Game manuals for OverDrive's viewer, made on a PC from PDF files (needs Python with Pillow and numpy, and pdftoppm and pdfinfo from poppler-utils).
  python3 manual.py "Doom (World).pdf"                    -> "Doom (World).MAN"
  python3 manual.py FOLDER [OUTPUT FOLDER]                -> a .MAN file for every PDF in the folder
Copy the .MAN files to the card, in any folder. A manual belongs to a game when the names before the dot are the same, or when OverDrive knows both
as the same game ("Doom.MAN" fits "Doom (World).j64"). Two pages side by side are cut into two; the back cover beside the
front cover goes to the end, and empty pages are left out."""
import os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
NORMAL, LARGE, MOST = 304, 560, 0x3F000                    # widths; the viewer has room for this many bytes of a page
def words(q, n): a = np.array((q.getpalette() + [0] * 768)[:n * 3]).reshape(n, 3); v = a[:, 0] >> 3 << 11 | a[:, 2] >> 3 << 6 | a[:, 1] >> 2; v[v == 0] = 1; return v.astype('>u2').tobytes()
def code4(line):                                           # two pixels a byte; 15 in the high half: a run, its length - 3 in 8 bits around the colour
    out = bytearray(); n = len(line); i = 0; same = np.flatnonzero(np.diff(line)) + 1; ends = np.append(same, n); k = 0
    while i < n:
        while ends[k] <= i: k += 1
        run = int(ends[k]) - i; c = int(line[i])
        if run >= 3: run = min(run, 258); out += bytes((0xF0 | run - 3 >> 4, c << 4 | run - 3 & 15)); i += run
        else: out.append(c << 4 | int(line[i + 1] if i + 1 < n else c)); i += 2
    return bytes(out)
def code8(line):                                           # a byte a pixel; 255: a run, length, colour
    out = bytearray(); n = len(line); i = 0; ends = np.append(np.flatnonzero(np.diff(line)) + 1, n); k = 0
    while i < n:
        while ends[k] <= i: k += 1
        run = min(int(ends[k]) - i, 255); c = int(line[i])
        if run >= 4: out += bytes((255, run, c)); i += run
        else: out += bytes([c]) * run; i += run
    return bytes(out)
def level(im, wide, may8, sharp=1):
    h = max(1, round(im.height * wide / im.width)); p = im.resize((wide, min(h, 2000)), Image.LANCZOS); p = p.filter(ImageFilter.UnsharpMask(1, 70, 1)) if sharp else p; a = np.asarray(p).astype(int); grey = np.abs(a - a.mean(2, keepdims=True)).mean() < 4
    if grey: p = p.convert('L').convert('RGB')
    q = p.quantize(15, Image.Quantize.MEDIANCUT, dither=0); off = np.abs(np.asarray(q.convert('RGB')).astype(int) - np.asarray(p)).mean(); bits = 4
    if may8 and off > 7: q = p.quantize(255, Image.Quantize.MEDIANCUT, dither=0); bits = 8
    elif off > 7: q = p.quantize(palette=q, dither=Image.Dither.FLOYDSTEINBERG)
    d = np.asarray(q).astype(int); lines = [(code4 if bits == 4 else code8)(l) for l in d]; pal = words(q, 15 if bits == 4 else 255) + bytes(2); at = len(pal) + 4 * len(lines); table = []
    for l in lines: table.append(at); at += len(l)
    data = pal + struct.pack(f'>{len(table)}I', *table) + b''.join(lines); return data + bytes(-len(data) % 4), (wide, len(lines), bits)
def empty(im): a = np.asarray(im.convert('L').resize((300, 400), Image.BOX)).astype(int)[24:376, 24:276]; b = np.asarray(im.convert('L').resize((300, 400), Image.BOX).filter(ImageFilter.GaussianBlur(12))).astype(int)[24:376, 24:276]; return (np.abs(a - b) > 14).sum() < 6 and a.std() < 25
def page(job):                                             # a scan: one page, two side by side, or a strip of overlays. cut: how many
    pdf, n, cut = job
    with tempfile.TemporaryDirectory() as t:
        subprocess.run(['pdftoppm', '-png', '-scale-to-x', '1200', '-scale-to-y', '-1', '-f', str(n), '-l', str(n), pdf, t + '/p'], check=True, stderr=subprocess.DEVNULL); im = Image.open(next(Path(t).glob('p*.png'))).convert('RGB')
    if cut == 3:                                           # a strip: without the white around it, by the shape of one overlay; the last one may be the first again
        y, x = np.nonzero(np.asarray(im.convert('L')) < 200); im = im.crop((x.min(), y.min(), x.max() + 1, y.max() + 1)); cut = max(1, round(im.width / im.height / 1.35))
    if cut < 0:                                            # a printed page (letter, A4): without its white margins
        y, x = np.nonzero(np.asarray(im.convert('L')) < 200); cut = 1
        if len(x): im = im.crop((max(0, x.min() - 16), max(0, y.min() - 16), min(im.width, x.max() + 17), min(im.height, y.max() + 17)))
    parts = [im.crop((im.width * i // cut, 0, im.width * (i + 1) // cut, im.height)) for i in range(cut)]; out = []
    if cut > 2 and np.abs(np.subtract(*(np.asarray(p.resize((40, 30))).astype(int) for p in (parts[0], parts[-1])))).mean() < 20: parts.pop()
    for p in parts:
        if empty(p): out.append(None); continue
        w = LARGE; big = level(p, w, 0)
        while len(big[0]) > MOST: w -= 40; big = level(p, w, 0)
        out.append((level(p, NORMAL, 1), big))
    return out
def convert(pdf, to):
    sizes = [(float(w), float(h)) if int(r) % 180 == 0 else (float(h), float(w)) for w, h, r in re.findall(r'^Page +\d+ size: +([\d.]+) x ([\d.]+).*\nPage +\d+ rot: +(\d+)', subprocess.run(['pdfinfo', '-f', '1', '-l', '250', str(pdf)], capture_output=True, text=True, errors='replace').stdout, re.M)]
    usual = sorted(w for w, h in sizes)[len(sizes) // 2]; cuts = [3 if w > 2.5 * h else -1 if 560 < w < 640 and h > 1.2 * w else 1 if w < 1.15 * h or w < .7 * usual else 2 for w, h in sizes]
    with ProcessPoolExecutor(int(os.environ.get('THREADS', max(1, min(8, (os.cpu_count() or 2) // 2))))) as pool: scans = list(pool.map(page, [(str(pdf), k + 1, c) for k, c in enumerate(cuts)]))
    first = cuts.index(2) if 2 in cuts else len(cuts)
    if first < 3 and len(cuts) - first > 2: scans.append([scans[first].pop(0)])       # the back cover
    pages = [p for q in scans for p in q if p][:250]
    at = 8 + 32 * len(pages); head = b'ODM1' + struct.pack('>HH', len(pages), 0); body = b''
    for p in pages:
        for data, (w, h, bits) in p: head += struct.pack('>IIHHHH', at + len(body), len(data), w, h, bits, 0); body += data
    to.write_bytes(head + body); print(f'{to.name}: {len(pages)} pages, {(len(head) + len(body)) / 1e6:.1f} MB'); return pages
if __name__ == '__main__':
    if len(sys.argv) not in (2, 3) or sys.argv[1].startswith('-'): sys.exit(__doc__)
    f = Path(sys.argv[1]); o = Path(sys.argv[2]) if len(sys.argv) == 3 else Path('.'); o.mkdir(exist_ok=True)
    for p in sorted(x for x in f.iterdir() if x.suffix.lower() == '.pdf') if f.is_dir() else [f]:
        try: convert(p, o / (p.stem + '.MAN'))
        except Exception as e: print(f'{p.name}: could not be converted ({e})')
