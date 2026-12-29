#!/usr/bin/env python3
"""Contact sheet of our own backgrounds behind a real board -> ../contact-sheets/new-backgrounds.png"""
import math, random
from PIL import Image, ImageDraw, ImageFont
from sheets import OUT, SHOTS, font
SOLID = [('Felt green', 0, 92, 40), ('Forest', 16, 56, 28), ('Teal', 0, 92, 92), ('Sea blue', 0, 72, 120),
         ('Royal blue', 24, 48, 136), ('Midnight', 12, 16, 60), ('Violet', 72, 36, 128), ('Plum', 84, 20, 84),
         ('Wine', 104, 12, 36), ('Jaguar red', 152, 12, 12), ('Rust', 136, 56, 16), ('Chocolate', 68, 40, 20),
         ('Olive', 84, 84, 24), ('Slate', 64, 76, 88), ('Charcoal', 36, 36, 40), ('Black', 0, 0, 0)]


def board():
    """cut out of a picture of the game: what can be reached from the edge is felt or shadow"""
    im = Image.open(SHOTS / '95-view-0.png').convert('RGB')
    w, h = im.size
    green = lambda p: p[1] > p[0] + 8 and p[1] > p[2] + 3 and p[0] < 24 and p[1] < 130
    out = im.convert('RGBA')
    todo, seen = [(0, 30)], {(0, 30)}
    while todo:
        x, y = todo.pop()
        p = im.getpixel((x, y))
        felt = max(im.getpixel((2, y))[1], 1)
        out.putpixel((x, y), (0, 0, 0, 130 if p[1] < felt * .8 else 0))
        for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= q[0] < w and 24 <= q[1] < h and q not in seen and green(im.getpixel(q)):
                seen.add(q); todo.append(q)
    out.paste((0, 0, 0, 0), (0, 0, w, 24)); out.paste((0, 0, 0, 0), (0, h - 8, 12, h))
    return out


def fade(a, b, c=None):
    im = Image.new('RGB', (320, 240))
    for y in range(240):
        t = y / 239
        p, q, u = (a, b, t) if c is None else ((a, b, t * 2) if t < .5 else (b, c, t * 2 - 1))
        for x in range(320):
            d = ((x * 2 + y * 3) % 4 - 1.5) * 1.6                      # a little dither: no bands in 16 bits
            im.putpixel((x, y), tuple(max(0, min(255, int(m + (n - m) * u + d))) & 0xF8 for m, n in zip(p, q)))
    return im


def spots(im, dark, light):
    """a jaguar's coat: broken rings with a dot, our own drawing"""
    rnd, d = random.Random(6), ImageDraw.Draw(im)
    for j in range(10):
        for i in range(12):
            x, y = i * 29 + (j % 2) * 14 + rnd.randint(-4, 4), j * 26 + rnd.randint(-4, 4)
            r, start = rnd.randint(7, 10), rnd.randint(0, 90)
            d.ellipse((x - r + 3, y - r + 3, x + r - 3, y + r - 3), fill=light)
            for k in range(4):
                d.arc((x - r, y - r, x + r, y + r), start + k * 90, start + k * 90 + rnd.randint(50, 70), fill=dark, width=4)
            if rnd.random() < .6: d.ellipse((x - 1, y - 1, x + 2, y + 2), fill=dark)
    return im


def stars(im):
    rnd = random.Random(3)
    for _ in range(110):
        v = rnd.randint(90, 190); im.putpixel((rnd.randrange(320), rnd.randrange(24, 240)), (v, v, min(255, v + 40)))
    return im


if __name__ == '__main__':
    B = board()
    def show(im):
        im = im.convert('RGBA'); im.alpha_composite(B)
        d = ImageDraw.Draw(im); d.rectangle((0, 0, 319, 20), fill=(0, 16, 48))
        return im.convert('RGB')
    big = [('A  Jaguar coat, black on red', spots(fade((104, 8, 8), (56, 0, 0)), (12, 0, 0), (80, 4, 4))),
           ('B  Ember: black to red', fade((0, 0, 0), (48, 0, 0), (160, 16, 8))),
           ('C  Twilight: blue to purple', fade((16, 32, 112), (48, 24, 112), (96, 24, 112))),
           ('D  Night sky: midnight to violet, with stars', stars(fade((4, 6, 32), (28, 16, 80), (72, 28, 104))))]
    im = Image.new('RGB', (1320, 2 * 530 + 50 + 4 * 286), (30, 30, 30)); d = ImageDraw.Draw(im)
    for i, (t, b) in enumerate(big):
        x, y = i % 2 * 660, i // 2 * 530
        d.text((x + 12, y + 6), t, font=font, fill='white'); im.paste(show(b).resize((640, 480), Image.NEAREST), (x + 10, y + 44))
    d.text((12, 1066), 'E  Plain colors, 16 to choose from', font=font, fill='white')
    small = ImageFont.truetype(font.path, 20)
    for i, (t, *c) in enumerate(SOLID):
        x, y = i % 4 * 330, 1108 + i // 4 * 284
        im.paste(show(Image.new('RGB', (320, 240), tuple(c))), (x + 5, y + 28)); d.text((x + 8, y), f'{i + 1}  {t}', font=small, fill='white')
    im.save(OUT / 'new-backgrounds.png')
