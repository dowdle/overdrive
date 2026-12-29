#!/usr/bin/env python3
"""Contact sheets to choose from: KMahjongg's tile sets and backgrounds as they would look on the Jaguar (scaled down, not
yet touched up by hand) -> ../contact-sheets.  Needs Inkscape, Pillow and pictures of the game in ../shots."""
import gzip, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from mkart import IDS
LIB = Path('/usr/share/kmahjongglib')
OUT = Path(__file__).resolve().parent.parent.parent / 'contact-sheets'
SHOTS = OUT.parent / 'shots'
SETS = [('default', 'Default'), ('classic', 'Classic'), ('traditional', 'Traditional'), ('jade', 'Imperial Jade'),
        ('egypt', 'Ancient Egyptians'), ('alphabet', 'Alphabet')]
BACKS = [('default', 'Default (pattern)', (50, 70)), ('wood_light', 'Light Wood (pattern)', (205, 180)),
         ('chinese_landscape', 'Chinese Landscape', None), ('egyptian', 'Egyptian', None), ('summerfield', 'Summer Field', None)]
font = ImageFont.truetype('/usr/share/fonts/google-noto/NotoSerif-SemiCondensedBold.ttf', 26)


def export(name):
    with tempfile.TemporaryDirectory() as d:
        svg = Path(d) / 't.svg'
        svg.write_bytes(gzip.decompress((LIB / f'tilesets/{name}.svgz').read_bytes()))
        acts = ''.join(f'export-id:{i};export-id-only;export-filename:{d}/{i}.png;export-width:220;export-background-opacity:0;export-do;'
                       for i in IDS + ['TILE_1'])
        subprocess.run(['inkscape', str(svg), '--actions=' + acts], capture_output=True, check=True)
        return {i: Image.open(f'{d}/{i}.png').convert('RGBA').copy() for i in IDS + ['TILE_1'] if Path(f'{d}/{i}.png').exists()}


def tile(art, name, w, h):
    t = art.get('TILE_1')
    c = t.getpixel((t.width // 2, t.height // 2)) if t else (250, 246, 226, 255)
    im = Image.new('RGBA', (w + 3, h + 3), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for i, f in ((3, .4), (2, .6), (1, .75)):
        d.rectangle((i, i, w - 1 + i, h - 1 + i), fill=tuple(int(v * f) for v in c[:3]) + (255,))
    d.rectangle((0, 0, w - 1, h - 1), fill=tuple(int(v * .45) for v in c[:3]) + (255,))
    d.rectangle((1, 1, w - 1, h - 1), fill=c[:3] + (255,))
    if name in art:
        im.alpha_composite(art[name].resize((w - 2, h - 2), Image.LANCZOS), (1, 1))
    return im


def sheet(item):
    name, title = item
    art = export(name)
    im = Image.new('RGB', (42 // 2 * 84 + 24, 60 + 2 * 112 + 2 * 108 + 20), (0, 84, 34))
    d = ImageDraw.Draw(im)
    d.text((14, 12), f'{title}:  on the board (18 x 24, four times enlarged)  and in the magnifier (36 x 48, twice)', font=font, fill='white')
    for i, n in enumerate(IDS):
        x, y = 14 + i % 21 * 84, i // 21
        t = tile(art, n, 18, 24); im.paste(t.resize((t.width * 4, t.height * 4), Image.NEAREST), (x, 60 + y * 112), t.resize((t.width * 4, t.height * 4), Image.NEAREST))
        t = tile(art, n, 36, 48); im.paste(t.resize((t.width * 2, t.height * 2), Image.NEAREST), (x, 290 + y * 108), t.resize((t.width * 2, t.height * 2), Image.NEAREST))
    im.save(OUT / f'tiles-{name}.png')
    return im, [i for i in IDS if i not in art]


def board():
    """the tiles of a picture of the game without the felt"""
    a, b = (Image.open(SHOTS / f).convert('RGB') for f in ('95-view-0.png', '05-won-off.png'))
    out = Image.new('RGBA', a.size)
    for y in range(26, a.height):
        for x in range(a.width):
            p, q = a.getpixel((x, y)), b.getpixel((x, y))
            if p != q:
                dark = p[0] < 12 and p[1] < q[1] and p[1] > p[0] + 20 and p[2] < 40
                out.putpixel((x, y), (0, 0, 0, 120) if dark else p + (255,))
    return out


def back(item):
    name, title, size = item
    with tempfile.TemporaryDirectory() as d:
        svg = Path(d) / 'b.svg'
        svg.write_bytes(gzip.decompress((LIB / f'backgrounds/{name}.svgz').read_bytes()))
        w, h = size or (320, 240)
        subprocess.run(['inkscape', str(svg), '-o', f'{d}/b.png', '-w', str(w), '-h', str(h)], capture_output=True, check=True)
        p = Image.open(f'{d}/b.png').convert('RGB')
    im = Image.new('RGB', (320, 240))
    for y in range(0, 240, h):
        for x in range(0, 320, w):
            im.paste(p, (x, y))
    im = im.point(lambda v: v & 0xF8).convert('RGBA')                # about the colours of 16 bits
    im.alpha_composite(BOARD)
    im = im.convert('RGB').resize((640, 480), Image.NEAREST)
    c = Image.new('RGB', (660, 530), (30, 30, 30)); c.paste(im, (10, 44))
    ImageDraw.Draw(c).text((12, 6), title, font=font, fill='white')
    return c


if __name__ == '__main__':
    OUT.mkdir(exist_ok=True)
    BOARD = board()
    with ThreadPoolExecutor(1) as ex:
        s, b = ex.map(sheet, SETS), ex.map(back, BACKS)
        s, b = list(s), list(b)
    for (n, _), (_, missing) in zip(SETS, s): print(n, 'missing:', missing)
    all_ = Image.new('RGB', (s[0][0].width, s[0][0].height * len(s)))
    for i, (im, _) in enumerate(s): all_.paste(im, (0, i * im.height))
    all_.save(OUT / 'all-tile-sets.png')
    grid = Image.new('RGB', (1320, 1590), (30, 30, 30))
    for i, im in enumerate(b): grid.paste(im, (i % 2 * 660, i // 2 * 530))
    grid.save(OUT / 'all-backgrounds.png')
