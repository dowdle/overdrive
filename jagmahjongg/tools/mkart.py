#!/usr/bin/env python3
"""Make the tile pictures from KMahjongg's default tile set (GPL-2.0-or-later, (c) 2006 Raquel Ravanini).

Writes art/tiles.png (7 sets of 42 tiles, 24 x 27: levels 0 to 4, selected, hint), art/lens.png (42 large tiles, 40 x 52) and
assets/marks.png (outlines, 20 x 26). Suits are drawn pixel by pixel after the originals; honors, flowers and
seasons are the original drawings scaled down. Needs Inkscape and Pillow.
Order: characters 1-9, bamboos 1-9, dots 1-9, winds N S E W, dragons white green red, flowers 1-4, seasons 1-4.
"""
import gzip, subprocess, tempfile
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

SVGZ = Path('/usr/share/kmahjongglib/tilesets/default.svgz')
OUT = Path(__file__).resolve().parent.parent / 'assets'
IVORY, RIM, SIDE, SIDE2 = (250, 246, 226), (104, 78, 44), (206, 178, 120), (120, 90, 48)
RED, GREEN, BLUE, INK = (204, 28, 16), (0, 124, 52), (24, 64, 184), (28, 28, 36)
IDS = [f'{s}_{i}' for s, n in (('CHARACTER', 9), ('BAMBOO', 9), ('ROD', 9), ('WIND', 4), ('DRAGON', 3),
                               ('FLOWER', 4), ('SEASON', 4)) for i in range(1, n + 1)]
FONT = {'1': '0110 1110 0110 0110 0110 1111', '2': '1110 0011 0011 0110 1100 1111',
        '3': '1110 0011 0110 0011 0011 1110', '4': '0011 0111 1011 1111 0011 0011',
        '5': '1111 1100 1110 0011 0011 1110', '6': '0110 1100 1110 1101 1101 0110',
        '7': '1111 0011 0011 0110 0110 0110', '8': '0110 1101 0110 1101 1101 0110',
        '9': '0110 1101 1101 0111 0011 0110', 'N': '1001 1101 1101 1011 1011 1001',
        'S': '0111 1100 0110 0011 0011 1110', 'E': '1111 1100 1110 1100 1100 1111',
        'W': '1001 1001 1001 1111 1111 1001'}

# Corner numbers and letters of the default set, 5 x 6
FONT5 = {'1': '00110 01110 00110 00110 00110 01111', '2': '01110 11011 00011 00110 01100 11111',
         '3': '11110 00011 01110 00011 00011 11110', '4': '00110 01110 10110 11111 00110 00110',
         '5': '11111 11000 11110 00011 00011 11110', '6': '01110 11000 11110 11011 11011 01110',
         '7': '11111 00011 00110 00110 01100 01100', '8': '01110 11011 01110 11011 11011 01110',
         '9': '01110 11011 11011 01111 00011 01110', 'N': '10001 11001 11101 10111 10011 10001',
         'S': '01111 11000 01110 00011 00011 11110', 'E': '11111 11000 11110 11000 11000 11111',
         'W': '10001 10001 10101 10101 11111 01010'}
# The characters 1 to 9 (9 x 7) and "ten thousand" below them (13 x 14), drawn by hand after the originals: scaled down
# they were a blot
NUMERAL = ('......... ......... ......... XXXXXXXXX ......... ......... .........',
           '......... .XXXXXXX. ......... ......... ......... XXXXXXXXX .........',
           '.XXXXXXX. ......... ......... ..XXXXX.. ......... ......... XXXXXXXXX',
           'XXXXXXXXX X..X.X..X X..X.X..X X.X..XX.X X.......X XXXXXXXXX .........',
           '..X.XXXXX .X....X.. XX..XXXX. .X...X.X. .X...X.X. .X..X..X. .X.XXXXXX',
           '....X.... ....X.... XXXXXXXXX ......... ..X...X.. .X.....X. X.......X',
           '...X..... ...X..XXX XXXXXX... ...X..... ...X..... ...X....X ...XXXXXX',
           '...X.X... ..X..X... ..X...X.. ..X...X.. .X....X.. .X.....X. X.......X',
           '...X..... XXXXXXX.. ...X..X.. ...X..X.. ..X...X.. .X....X.X X.....XXX')
WAN = ('...X.....X... XXXXXXXXXXXXX ...X.....X... ..XXXXXXXXX.. ..X...X...X.. ..XXXXXXXXX.. ..X...X...X.. '
       '..XXXXXXXXX.. ......X...... XXXXXXXXXXXXX X.....X.....X X..X..X..X..X X..XXXXXXX..X X..........XX')


def originals():
    with tempfile.TemporaryDirectory() as d:
        svg = Path(d) / 't.svg'
        svg.write_bytes(gzip.decompress(SVGZ.read_bytes()))
        acts = ''.join(f'export-id:{i};export-id-only;export-filename:{d}/{i}.png;export-dpi:288;export-do;'
                       for i in IDS)
        subprocess.run(['inkscape', str(svg), '--actions=' + acts], capture_output=True, check=True)
        return {i: Image.open(f'{d}/{i}.png').convert('RGBA').copy() for i in IDS}


def shrink(im, box, size, gain=1.0):
    """Part of the drawing (box in fractions) scaled to size; gain > 1 keeps thin lines dark."""
    w, h = im.size
    im = im.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)))
    p = Image.new('RGBA', im.size)                      # premultiplied, or the edges get dirty
    p.putdata([(r * a // 255, g * a // 255, b * a // 255, a) for r, g, b, a in im.getdata()])
    p = p.resize(size, Image.BOX)
    out = Image.new('RGBA', size)
    px = []
    for r, g, b, a in p.getdata():
        if a:
            r, g, b = (min(255, c * 255 // a) for c in (r, g, b))
            if r > g + 40:
                r, g, b = RED
            elif g > r + 25:
                r, g, b = GREEN
        px.append((r, g, b, min(255, int(a * gain))))
    out.putdata(px)
    return out


def reduce(im, box, size, gain):
    """shrink() without its bright fringe: resize() already takes care of transparent pixels, so nothing is divided by
    the transparency a second time."""
    w, h = im.size
    p = im.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h))).resize(size, Image.BOX)
    px = []
    for r, g, b, a in p.getdata():
        if r > g + 40:
            r, g, b = RED
        elif g > r + 25:
            r, g, b = GREEN
        a = min(255, int(a * gain))
        px.append((r, g, b, a if a > 40 else 0))
    p.putdata(px)
    return p


def body(w, h, side):
    """A block seen from the upper left: ivory, then a bamboo back; the right side lies in the shade."""
    im = Image.new('RGBA', (w + side, h + side))
    d = ImageDraw.Draw(im)
    bottom, right = ((226, 210, 170), (196, 172, 124), (92, 112, 52)), ((190, 172, 130), (156, 132, 88), (62, 78, 34))
    for i in range(side, 0, -1):
        d.rectangle((i, i, w - 1 + i, h - 1 + i), fill=right[i - 1])
        d.line((i, h - 1 + i, w - 1 + i, h - 1 + i), fill=bottom[i - 1])
    d.rectangle((0, 0, w - 1, h - 1), fill=IVORY)
    d.line((0, 0, w - 1, 0), fill=RIM)                    # dark top and left edges: raised tiles stand out
    d.line((0, 0, 0, h - 1), fill=RIM)
    return im


def variant(im, light=1.0, tint=None):
    """The same tile darker (lower levels lie in the shade) or with its face seen through coloured glass."""
    out = im.copy()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if a:
                c = [int(v * light) for v in (r, g, b)]
                if tint and x < 18 and y < 24:
                    c = [int(v * .5 + t * .5) for v, t in zip(c, tint)]
                    if x in (0, 17) or y in (0, 23):
                        c = [int(t * .8) for t in tint]
                out.putpixel((x, y), (*c, 255))
    return out


def glyph(im, ch, x, y, col):
    for j, row in enumerate(FONT[ch].split()):
        for i, c in enumerate(row):
            if c == '1':
                im.putpixel((x + i, y + j), col + (255,))


def corner(im, ch, x, y, col):
    drawn(im, FONT5[ch].replace('0', '.').replace('1', 'X'), x, y, col)


def drawn(im, rows, x, y, col):
    for j, row in enumerate(rows.split()):
        for i, c in enumerate(row):
            if c == 'X':
                im.putpixel((x + i, y + j), col + (255,))


def dot(im, x, y, s, col):
    d = ImageDraw.Draw(im)
    d.rectangle((x + 1, y, x + s - 2, y + s - 1), fill=col)
    d.rectangle((x, y + 1, x + s - 1, y + s - 2), fill=col)
    if s == 5:
        im.putpixel((x + 2, y + 2), IVORY + (255,))
    elif s == 4:
        d.rectangle((x + 1, y + 1, x + 2, y + 2), fill=tuple((c + 255) // 2 for c in col))


def stick(im, x, y, h, col):
    d = ImageDraw.Draw(im)
    d.rectangle((x, y, x + 2, y + h - 1), fill=col)
    lite = tuple((c + 2 * 235) // 3 for c in col)
    d.line((x + 1, y + 1, x + 1, y + h - 2), fill=lite)
    im.putpixel((x + 1, y + h // 2), col + (255,))


def small(name, src):
    im = body(18, 24, 3)
    kind, n = name.split('_')
    n = int(n)
    if kind == 'CHARACTER':
        corner(im, str(n), 2, 1, INK)
        drawn(im, NUMERAL[n - 1], 8, 1, INK)
        drawn(im, WAN, 3, 9, RED)
    elif kind == 'BAMBOO':
        corner(im, str(n), 1, 1, INK)
        G, R, B = GREEN, RED, BLUE
        three, two = (8, 13, 18), (8, 16)                # y of the rows: sticks 5 or 7 high
        L, M, Q = 2, 7, 12                               # x of the columns
        art = {2: [(M, y, 7, G) for y in two],
               3: [(M, 8, 7, G), (L, 16, 7, G), (Q, 16, 7, G)],
               4: [(x, y, 7, c) for x, y, c in ((L, 8, B), (Q, 8, G), (L, 16, G), (Q, 16, B))],
               5: [(L, 8, 7, G), (Q, 8, 7, B), (L, 16, 7, B), (Q, 16, 7, G), (M, 12, 7, R)],
               6: [(x, y, 7, G if y == 8 else B) for y in two for x in (L, M, Q)],
               7: [(M, 2, 5, R)] + [(x, y, 7, G if x != M else B) for y in two for x in (L, M, Q)],
               8: [(x, y, 7, G if y == 8 else B) for y in two for x in (2, 6, 10, 14)],
               9: [(x, y, 5, c) for x, c in ((L, G), (M, R), (Q, B)) for y in three]}
        if n == 1:
            im.alpha_composite(reduce(src, (.08, 0, .95, 1), (13, 21), 1.7), (4, 2))
            ImageDraw.Draw(im).rectangle((1, 1, 5, 7), fill=IVORY)
            corner(im, '1', 1, 1, INK)
        for a in art.get(n, []):
            stick(im, *a)
    elif kind == 'ROD':
        corner(im, str(n), 1, 1, INK)
        G, R, B = GREEN, RED, BLUE
        art = {2: [(6, 9, 5, G), (6, 17, 5, B)],
               3: [(12, 6, 5, B), (7, 12, 5, R), (2, 18, 5, G)],
               4: [(2, 9, 5, B), (11, 9, 5, G), (2, 17, 5, G), (11, 17, 5, B)],
               5: [(2, 8, 5, B), (12, 8, 5, G), (2, 18, 5, G), (12, 18, 5, B), (7, 13, 5, R)],
               6: [(x, y, 4, c) for x in (7, 13) for y, c in ((3, G), (10, R), (17, R))],
               7: [(7, 1, 4, G), (10, 5, 4, G), (13, 9, 4, G)] + [(x, y, 4, R) for x in (3, 9) for y in (13, 18)],
               8: [(x, y, 4, B) for x in (7, 13) for y in (2, 7, 12, 17)],
               9: [(x, y, 4, c) for x in (2, 7, 12) for y, c in ((8, G), (13, R), (18, B))]}
        if n == 1:
            d = ImageDraw.Draw(im)
            d.ellipse((2, 8, 15, 21), fill=BLUE)
            d.ellipse((4, 10, 13, 19), fill=IVORY)
            d.ellipse((5, 11, 12, 18), fill=GREEN)
            d.ellipse((7, 13, 10, 16), fill=RED)
        for a in art.get(n, []):
            dot(im, *a)
    elif kind == 'WIND':
        im.alpha_composite(reduce(src, (.03, .08, .97, 1), (15, 18), 1.7), (2, 5))
        ImageDraw.Draw(im).rectangle((1, 1, 6, 7), fill=IVORY)
        corner(im, 'NSEW'[n - 1], 1, 1, BLUE)
    elif kind == 'DRAGON':
        if n == 1:
            d = ImageDraw.Draw(im)
            d.rectangle((3, 3, 14, 20), outline=BLUE)
            d.rectangle((4, 4, 13, 19), outline=(120, 150, 220))
            d.rectangle((5, 5, 12, 18), outline=BLUE)
        else:
            im.alpha_composite(reduce(src, (.05, .05, .95, .95), (16, 20), 1.6), (1, 2))
    else:                                                # one background colour for each matching group
        tint = (255, 222, 226) if kind == 'FLOWER' else (214, 236, 255)
        d = ImageDraw.Draw(im)
        d.rectangle((1, 1, 17, 23), fill=tint)
        im.alpha_composite(reduce(src, (.03, .0, .97, 1), (16, 21), 1.5), (1, 2))
        x = 12 if kind == 'FLOWER' else 1
        d.rectangle((x - (kind == 'FLOWER'), 1, x + 4, 7), fill=tint)
        if kind == 'SEASON':
            d.rectangle((11, 1, 16, 6), fill=tint)
        corner(im, str(n), x, 1, INK)
    return im


def large(name, src):
    im = Image.new('RGBA', (40, 52), (255, 208, 40, 255))
    im.paste(body(36, 48, 0), (2, 2))
    if name[:4] in ('FLOW', 'SEAS'):
        ImageDraw.Draw(im).rectangle((3, 3, 36, 48), fill=(255, 222, 226) if name[0] == 'F' else (214, 236, 255))
    if name == 'DRAGON_1':
        d = ImageDraw.Draw(im)
        for i, c in enumerate((BLUE, BLUE, IVORY, BLUE)):
            d.rectangle((8 + i, 8 + i, 31 - i, 43 - i), outline=c)
    im.alpha_composite(shrink(src, (0, 0, 1, 1), (33, 43), 1.3), (4, 5))
    return im


def outline(c1, c2):
    im = Image.new('RGBA', (20, 26))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 19, 25), outline=c1)
    d.rectangle((1, 1, 18, 24), outline=c2)
    return im


def banner(text, w, h, size=46):
    """Large golden letters with a dark edge, no half transparent pixels."""
    font = ImageFont.truetype('/usr/share/fonts/google-noto/NotoSerif-SemiCondensedBold.ttf', size)
    mask = Image.new('L', (w, h))
    ImageDraw.Draw(mask).text((w // 2, h // 2 - (8 if 'g' in text else 2)), text, font=font, fill=255, anchor='mm')
    out = Image.new('RGBA', (w, h))
    on = lambda x, y: 0 <= x < w and 0 <= y < h and mask.getpixel((x, y)) > 110
    rows = [y for y in range(h) if any(on(x, y) for x in range(w))]
    for y in range(h):
        k = max(0, min(1, (y - rows[0]) / (rows[-1] - rows[0])))
        k = abs(k - .45) / .55
        for x in range(w):
            if on(x, y):
                c = (255, int(245 - 105 * k), int(150 - 140 * k))
                out.putpixel((x, y), (*((255, 255, 230) if not on(x - 1, y - 1) else c), 255))
            elif any(on(x + i, y + j) for i in (-2, -1, 0, 1, 2) for j in (-2, -1, 0, 1, 2)):
                out.putpixel((x, y), (120, 24, 16, 255))
            elif any(on(x - i, y - i) for i in (3, 4, 5)):
                out.putpixel((x, y), (8, 24, 12, 255))
    return out


def cartoon(w, h, draw):
    """Flat drawing with a dark outline: drawn 6 times as large, scaled down, no half transparent pixels."""
    k = 6
    big = Image.new('RGBA', (w * k, h * k))
    draw(ImageDraw.Draw(big), k)
    pre = Image.new('RGBA', big.size)                    # premultiplied, or the edges get dirty
    pre.putdata([p if p[3] else (0, 0, 0, 0) for p in big.getdata()])
    im = Image.new('RGBA', (w, h))
    im.putdata([tuple(min(255, c * 255 // p[3]) for c in p[:3]) + (255,) if p[3] > 127 else (0, 0, 0, 0)
                for p in pre.resize((w, h), Image.BOX).getdata()])
    return im


SKIN, SKIN2, EDGE = (132, 200, 72), (92, 160, 52), (20, 56, 24)


def turtle_parts():
    """The turtle on the title screen, seen from above and swimming to the right; its shell are real tiles."""
    def poly(d, k, pts, spots):
        p = smooth([(x * k, y * k) for x, y in pts])
        d.polygon(p, fill=SKIN)
        d.line(p + p[:2], fill=EDGE, width=2 * k, joint='curve')
        for x, y, r in spots:
            d.ellipse(((x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k), fill=SKIN2)

    def head(closed):
        def f(d, k):
            e = lambda x0, y0, x1, y1, **a: d.ellipse((x0 * k, y0 * k, x1 * k, y1 * k), **a)
            d.rounded_rectangle((-20 * k, 15 * k, 34 * k, 41 * k), 6 * k, fill=SKIN, outline=EDGE, width=2 * k)
            e(12, 3, 62, 53, fill=SKIN, outline=EDGE, width=2 * k)
            d.rectangle((0, 17 * k, 22 * k, 39 * k), fill=SKIN)
            for x, y, r in ((6, 24, 3), (12, 33, 3), (20, 26, 2)):
                e(x - r, y - r, x + r, y + r, fill=SKIN2)
            for y in (15, 41):                           # the eyes
                if closed:
                    d.arc((34 * k, (y - 6) * k, 50 * k, (y + 6) * k), 20, 160, fill=EDGE, width=2 * k)
                else:
                    e(33, y - 9, 51, y + 9, fill=(255, 255, 255), outline=EDGE, width=2 * k)
                    e(41, y - 5, 50, y + 5, fill=(16, 24, 20))
                    e(45, y - 4, 48, y - 1, fill=(255, 255, 255))
            d.arc((40 * k, 18 * k, 59 * k, 38 * k), -55, 55, fill=EDGE, width=2 * k)      # the smile
            for y in (24, 32):
                e(33, y - 2, 37, y + 2, fill=(236, 140, 110))
        return cartoon(64, 56, f)
    front = cartoon(56, 48, lambda d, k: poly(d, k, [(34, 47), (40, 30), (30, 14), (10, 3), (3, 6), (10, 18), (15, 32),
                                                     (18, 47)], [(16, 11, 3), (25, 19, 4), (22, 32, 3), (31, 34, 3)]))
    hind = cartoon(40, 32, lambda d, k: poly(d, k, [(37, 31), (34, 16), (20, 6), (5, 4), (3, 10), (12, 18), (20, 31)],
                                             [(12, 9, 2), (21, 14, 3), (28, 22, 3)]))
    tail = cartoon(32, 16, lambda d, k: poly(d, k, [(31, 3), (18, 4), (2, 8), (18, 12), (31, 13)], []))
    flip = lambda im: im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    return {'head': head(False), 'head2': head(True), 'front': front, 'front2': flip(front), 'hind': hind,
            'hind2': flip(hind), 'tail': tail}


def smooth(p, n=8):                                      # closed Catmull-Rom curve
    out = []
    for i in range(len(p)):
        a, b, c, e = (p[(i + j) % len(p)] for j in (-1, 0, 1, 2))
        for t in (s / n for s in range(n)):
            out.append(tuple(.5 * (2 * b[m] + (c[m] - a[m]) * t + (2 * a[m] - 5 * b[m] + 4 * c[m] - e[m]) * t * t +
                                   (3 * b[m] - a[m] - 3 * c[m] + e[m]) * t ** 3) for m in (0, 1)))
    return out


def claude():
    """Claude Code's little creature, from its block characters (quarters of 2 x 4 pixels)."""
    im = Image.new('RGBA', (36, 24))
    quarter = {'█': 15, '▐': 10, '▌': 5, '▛': 7, '▜': 11, '▝': 2, '▘': 1}      # bits: upper left, upper right, lower ...
    for r, row in enumerate((' ▐▛███▜▌ ', '▝▜█████▛▘', '  ▘▘ ▝▝  ')):
        for c, ch in enumerate(row):
            for b in range(4):
                if quarter.get(ch, 0) >> b & 1:
                    x, y = c * 4 + (b & 1) * 2, r * 8 + (b >> 1) * 4
                    ImageDraw.Draw(im).rectangle((x, y, x + 1, y + 3), fill=(217, 119, 87))
    return im


def star(r):
    im = Image.new('RGBA', (16, 16))
    for y in range(16):
        for x in range(16):
            dx, dy = abs(x - 7), abs(y - 7)
            if (dx == 0 and dy <= r) or (dy == 0 and dx <= r) or dx + dy <= r // 3:
                im.putpixel((x, y), (255, 255, 255, 255) if dx + dy <= r // 2 + 1 else (255, 236, 130, 255))
    return im


def main():
    OUT.mkdir(exist_ok=True)
    src = originals()
    sets = [dict(light=v) for v in (.87, .91, .94, .97, 1)] + [dict(tint=(255, 176, 0)), dict(tint=(0, 160, 255))]
    t = Image.new('RGBA', (24, 27 * len(IDS) * len(sets)))
    big = Image.new('RGBA', (40, 52 * len(IDS)))
    for i, n in enumerate(IDS):
        face = small(n, src[n])
        for s, how in enumerate(sets):
            t.paste(variant(face, **how), (0, 27 * (s * len(IDS) + i)))
        big.paste(large(n, src[n]), (0, 52 * i))
    (OUT.parent / 'art').mkdir(exist_ok=True)
    t.save(OUT.parent / 'art' / 'tiles.png')
    big.save(OUT.parent / 'art' / 'lens.png')
    banner('YOU WON!', 240, 56).save(OUT.parent / 'art' / 'banner.png')
    banner('JagJongg', 240, 60, 50).save(OUT.parent / 'art' / 'logo.png')
    for name, im in turtle_parts().items():
        im.save(OUT.parent / 'art' / f't_{name}.png')
    claude().save(OUT.parent / 'art' / 'claude.png')
    st = Image.new('RGBA', (16, 32))
    st.paste(star(4), (0, 0))
    st.paste(star(7), (0, 16))
    st.save(OUT.parent / 'art' / 'stars.png')
    ct = Image.new('RGBA', (48, 40))                         # a cartridge, for the moment of saving
    d = ImageDraw.Draw(ct)
    d.rounded_rectangle((3, 2, 44, 33), 3, fill=(52, 54, 60, 255), outline=(12, 12, 14, 255))
    d.line((5, 3, 42, 3), fill=(120, 124, 134, 255))
    for x in (6, 8, 39, 41):                                 # grip
        d.line((x, 8, x, 28), fill=(28, 29, 33, 255))
    d.rectangle((11, 7, 36, 26), fill=(150, 20, 16, 255), outline=(232, 184, 60, 255))
    d.rectangle((18, 10, 29, 23), fill=(246, 240, 222, 255), outline=(90, 70, 40, 255))
    d.ellipse((20, 13, 27, 20), fill=(20, 60, 170, 255))
    d.ellipse((22, 15, 25, 18), fill=(246, 240, 222, 255))
    d.rectangle((9, 34, 38, 38), fill=(30, 90, 50, 255), outline=(12, 12, 14, 255))
    for x in range(11, 38, 3):                               # contacts
        d.line((x, 35, x, 38), fill=(236, 196, 80, 255))
    ct.save(OUT.parent / 'art' / 'cart.png')
    m = Image.new('RGBA', (20, 26 * 5))
    for i, c in enumerate((((255, 40, 0), (255, 140, 0)), ((255, 255, 255), (255, 60, 0)),   # cursor, two phases
                           ((255, 230, 0), (255, 230, 0)), ((0, 220, 255), (0, 120, 255)))):  # selected, hint
        m.paste(outline(*c), (0, 26 * i))
    arrow = ('X', 'XX', 'X.X', 'X..X', 'X...X', 'X....X', 'X.....X', 'X......X', 'X.......X', 'X........X', 'X.....XXXXX',
             'X..X..X', 'X.X X..X', 'XX  X..X', 'X    X..X', '     X..X', '      XX')
    for y, row in enumerate(arrow):                          # the mouse pointer
        for x, c in enumerate(row):
            if c != ' ':
                m.putpixel((x, 26 * 4 + y), (16, 16, 16, 255) if c == 'X' else (255, 255, 255, 255))
    m.save(OUT / 'marks.png')
    note = ('....XXXXXX', '....XXXXXX', '....X....X', '....X....X', '....X....X', '....X....X', '.XXXX.XXXX', 'XXXXXXXXXX',
            'XXXXXXXXXX', '.XXX..XXX.')
    speaker = ('....X.....X.', '...XX..X...X', 'XXXXX...X..X', 'XXXXX.X.X..X', 'XXXXX.X.X..X', 'XXXXX.X.X..X', 'XXXXX.X.X..X',
               'XXXXX...X..X', '...XX..X...X', '....X.....X.')
    ic = Image.new('RGBA', (16, 60))                         # music on, off, effects on, off, pause, turn
    for i, (art, on) in enumerate(((note, 1), (note, 0), (speaker, 1), (speaker, 0))):
        for y, row in enumerate(art):
            for x, c in enumerate(row):
                if c == 'X':
                    ic.putpixel((x, i * 10 + y), (255, 255, 0, 255) if on else (120, 140, 125, 255))
        if not on:
            for y in range(10):
                for x in (y + 1, y + 2):
                    ic.putpixel((x, i * 10 + y), (255, 60, 30, 255))
    for x in (1, 6):
        ImageDraw.Draw(ic).rectangle((x, 41, x + 2, 48), fill=(255, 255, 0))
    turn = ('....XXXX..X.', '..XX....XXX.', '.X......XXX.', '.X.....XXXX.', 'X...........', '...........X', '.XXXX.....X.',
            '.XXX......X.', '.XXX....XX..', '.X..XXXX....')
    for y, row in enumerate(turn):
        for x, c in enumerate(row):
            if c == 'X':
                ic.putpixel((x, 50 + y), (255, 255, 0, 255))
    ic.save(OUT / 'icons.png')
    mini = Image.new('RGBA', (8, 7 * 5))                     # tiles of the layout chooser: 4 x 6 and a side, 5 levels
    d = ImageDraw.Draw(mini)
    for z, light in enumerate((.70, .78, .86, .93, 1)):
        y = 7 * z
        d.rectangle((1, y + 1, 4, y + 6), fill=(70, 74, 40))
        d.rectangle((0, y, 3, y + 5), fill=RIM)
        d.rectangle((1, y + 1, 3, y + 5), fill=tuple(int(c * light) for c in IVORY))
    mini.save(OUT / 'mini.png')
    f = Image.new('RGBA', (76, 66))
    d = ImageDraw.Draw(f)
    d.rectangle((0, 0, 75, 65), outline=(255, 200, 40))
    d.rectangle((1, 1, 74, 64), outline=(255, 140, 0))
    f.save(OUT / 'cellframe.png')


if __name__ == '__main__':
    main()
