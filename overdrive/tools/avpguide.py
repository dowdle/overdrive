#!/usr/bin/env python3
"""tools/avpguide.py OUT.MAN: the guide of AvP: The Easy Version (text of doc/avp-easy-guide.pdf in ~/claude/avp), set for the screen of the Jaguar: every page fits without scrolling."""
import struct, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import manual as M
P = Path(__file__).resolve().parent.parent; N = '/usr/share/fonts/google-noto/NotoSans-'; W, H = 304, 212
BACK, TEXT, HEAD, KEY, DIM, LINE = (6, 10, 26), (236, 238, 244), (255, 214, 64), (120, 226, 140), (164, 172, 196), (60, 76, 120)
# a page: title, then t text, b point, n numbered, k (key, what), h small heading, p picture; a page that gets too long goes on on the next one
G = [
 ('What is new', [('b', '*Easy Marine:* all four weapons, the motion tracker, full health and full ammo from the start. Each can be switched off (health, ammo) or is optional (security cards).'),
  ('b', '*Easy Predator:* all four weapons and full health from the start. Both can be switched off.'), ('b', '*Predator without the number pad:* tap C for the next weapon, Option + C for the next vision filter, Option + Up for the med-pack.'),
  ('t', 'The Alien plays as in the original, but also has the maps and the help.'), ('/',), ('b', '*Maps* of all areas, with the items, doors, lifts and airducts that your character can use.'), ('b', '*Controls screen* with a picture of the controller, for each character.'), ('b', '*Help pages:* the game in general on the title menu; while paused, everything about your character.'),
  ('b', '*6 MB cartridge* instead of 4 MB, for more help.'), ('b', '*No number pad needed* for anything. Its keys still work as before.')]),
 ('Controls: Marine', [('k', 'Up / Down', 'walk'), ('k', 'Left / Right', 'turn'), ('k', 'C + Left / Right', 'sidestep'), ('k', 'A', 'doors, computers, airducts'), ('k', 'B', 'fire'), ('k', 'Option', 'tap: next weapon'), ('k', 'Number pad', 'not needed')]),
 ('Controls: Alien', [('k', 'Up / Down', 'walk'), ('k', 'Left / Right', 'turn'), ('k', 'Option + Left / Right', 'sidestep'), ('k', 'A', 'claw attack; doors, airducts'), ('k', 'B', 'tail attack'), ('k', 'C', 'jaw attack'), ('k', 'Number pad', 'not needed')]),
 ('Controls: Predator', [('k', 'Up / Down', 'walk'), ('k', 'Left / Right', 'turn'), ('k', 'C + Left / Right', 'sidestep'), ('k', 'A', 'doors'), ('k', 'B', 'attack'), ('k', 'C', 'tap: next weapon'), ('k', 'Option', 'tap: invisible on / off'), ('k', 'Option + C', 'next vision filter'), ('k', 'Option + Up', 'hold: med-pack'), ('k', 'Number pad', 'not needed; 1 to 6 still work')]),
 ('Predator: Option', [('t', 'The Predator becomes invisible, or visible again, when you let go of Option.'), ('t', 'The vision filters work only while invisible.'), ('t', 'Holding C with Left or Right is still the sidestep.'), ('t', 'For the med-pack, hold Option first and then Up, until your energy bar is full; it does nothing while your health is full.')]),
 ('While paused', [('k', 'A', 'map'), ('k', 'B', 'controls of your character'), ('k', 'C', 'help pages'), ('k', 'Option', 'display brightness and saving'), ('k', 'Pause', 'back to the game'), ('p', 'controls.png')]),
 ('Switches: Marine', [('t', 'Hold Option and press a button. A message shows ON or OFF.'), ('k', 'Option + A', 'Security cards, *off* at the start. ON gives you card 10, which opens all locks. OFF gives back the cards you really found.'), ('k', 'Option + B', 'Full health, *on* at the start. OFF: you can be hurt and die, as in the original.'), ('k', 'Option + C', 'Full ammo, *on* at the start. OFF: ammo runs out, as in the original.')]),
 ('Switches: Predator', [('t', 'Hold Option and press a button. A message shows ON or OFF.'), ('k', 'Option + A', 'All weapons, *on* at the start. OFF: only the weapons your honor points have earned: combi-stick at 150,000, smart disk at 350,000, shoulder cannon at 750,000.'), ('k', 'Option + B', 'Full health, *on* at the start. OFF: you can be hurt and die, as in the original.')]),
 ('The map', [('t', 'Press Pause, then A. Left and Right show the other areas. A, B or Pause goes back.'), ('t', 'The Marine sees everything. The Predator sees only health and the ship entrances, not the airducts, cards, weapons and ammo; the Alien sees the airducts, but no items and no lifts.'), ('t', 'In the area you are in, things vanish from the map when you take them. Other areas always show their main items as they were at the start, even if you have taken them.')]),
 ('', [('f', 'map.png')]),
 ('Signs on the map', [('k', 'Blinking arrow', 'you, and the way you are facing'), ('k', 'Red number', 'security card'), ('k', 'Green letter', 'S shotgun, P pulse rifle, F flamethrower, G smart gun, T motion tracker'), ('/',), ('k', 'Pink cross', 'health'), ('k', 'Blue dot', 'ammo'), ('k', 'L', 'lift'), ('k', 'J', 'lift that is jammed between sublevels 3 and 4'), ('k', 'Number + letter', 'airduct or ship entrance; the colour shows where it leads')]),
 ('Lines on the map', [('k', 'Yellow line', 'door'), ('k', 'Orange line', 'door that needs a card you do not have yet'), ('k', 'Red line', 'jammed or not in use'), ('k', 'Cyan line', 'airlock')]),
 ('Airducts and lifts', [('t', '*Airducts.* Both ends of a connection have the same label. Go in at 3B on sublevel 3 and you are at 3B inside the duct. Leave at 2D and you come out at 2D on sublevel 2.'), ('t', '*Lifts.* Walk in and face the big red arrows on the back wall. Ignore the small buttons on the side walls. Hold Up or Down and press A. If only the hatch moves, do it again.'),
  ('/',), ('t', 'Sublevel 1 is the top, sublevel 5 the bottom. The left lift does not run between sublevels 3 and 4; use the right one.'), ('t', 'The Alien can not use lifts, and the Predator can not use airducts.')]),
 ('Saving', [('n', 'Press Pause, then Option.'), ('n', 'Press Down until the arrow is at GAME 1, 2 or 3.'), ('n', 'Press B. A game already saved there is replaced.'), ('t', 'To load, choose RESTORE GAME on the title menu.')]),
 ('The Marine: goal', [('n', 'Find the security cards; higher cards open more doors. Cards 8 and 10 are on the Alien ship (from sublevel 5), card 9 is on the Predator ship (from sublevel 1).'), ('n', 'With card 10, start the self destruct at a computer in the command centre.'), ('n', 'You then have two minutes to reach the escape pod on sublevel 5. The right lift goes there; the left lift and the airducts go to the Alien ship.')]),
 ('The Marine: good to know', [('b', 'Aliens bleed acid: shoot from a distance and stay out of the pools.'), ('b', 'Facehugger on your face: press Left and Right quickly.'), ('b', 'The motion tracker also shows invisible Predators.'), ('/',), ('b', 'Med-lab computers heal you: card 4 to 6 up to 50 percent, card 7 to 9 up to 75, card 10 up to 100.'), ('b', 'In airlocks, close the door behind you before you open the next one. This is the same for all characters.')]),
 ('The Alien: goal', [('t', 'Free your Queen, who is a prisoner on the Predator ship. You start on the Alien ship at sublevel 5.'), ('t', 'You can not use lifts, so climb through the airducts:'), ('t', 'sublevel 5, *duct 5B*, sublevel 4, *duct 4B*, sublevel 3, *duct 3B*, sublevel 2, *duct 2B*, sublevel 1, Predator ship.'), ('t', 'You need no security cards.')]),
 ('The Alien: attacks', [('k', 'A', 'claw: close range'), ('k', 'B', 'tail: up to two metres, can stun'), ('k', 'C', 'jaw: strongest, very close; one bite kills a Marine, but he can not become a cocoon'), ('t', 'The bars above the attack signs show the strength of your next hit. Let them fill up between attacks and do not hold the button down.')]),
 ('The Alien: cocoons', [('t', 'You can not be healed, but cocoons give you up to three more lives.'), ('n', 'Hit a Marine quickly with claw, tail, claw (A, B, A).'), ('n', 'When COCOON THE ENEMY appears, walk forward over him until COCOON COMPLETED appears.'), ('n', 'The growth sign shows how far the new Alien is. When you die, you go on at your last cocoon. If none is ready, the game is over.')]),
 ('The Predator: goal', [('t', 'Kill the Alien Queen and take her skull. You start on the Predator ship at sublevel 1; the Queen is on the Alien ship at sublevel 5.'), ('t', 'You can not use the airducts. Take the right lift down to sublevel 4, then the left lift to sublevel 5.'), ('t', 'You need no security cards.')]),
 ('The Predator: weapons', [('k', 'Wrist blade', 'no points needed; close'), ('k', 'Combi-stick', '150,000; close, longer reach'), ('k', 'Smart disk', '350,000; thrown'), ('k', 'Shoulder cannon', '750,000; long; also hurts you if the target is close'), ('t', 'If your points fall below the number for a weapon, you lose it, unless all weapons are switched on.')]),
 ('The Predator: honor', [('t', '*A kill while visible:* with blade or stick all the points, with disk or cannon half the points.'), ('t', '*A kill while invisible:* with blade or stick you lose the points, with disk or cannon you lose double.'), ('k', 'Alien', '10,000'), ('k', 'Marine', '5,000'), ('k', 'Facehugger', '900'), ('k', 'Egg', '300'), ('k', 'Yellow drum', '100')]),
 ('The Predator: more', [('t', '*Invisible.* While invisible you see through one of five vision filters; Option + C shows the next one. Aliens find you anyway.'), ('t', '*Med-pack.* Food and medicine go into your med-pack. Hold Option and then Up to heal with it. With full health on you do not need it.')]),
 ('Testing still needed', [('n', 'Map: Predator without airducts and cards, Alien without items?'), ('n', 'Predator med-pack: full health off (Option + B), get hurt, find health, then hold Option and Up.'), ('n', 'Predator: tap C for all four weapons (with C + Left or Right the weapon must not change), then Option, and Option + C for the five filters. Try the switches Option + A and Option + B.'), ('n', 'Alien: make a cocoon with A, B, A. Is it as described?'), ('n', 'Marine: do the airduct labels match, and is a door that is red on the map really jammed?'), ('n', 'Is anything in the help pages wrong, missing or hard to understand?'),
  ('t', 'Not tried yet: a real Jaguar. Already tested on MiSTer: the 6 MB game, Easy Marine, maps, lifts, saving and loading, help for each character.'), ('t', 'If something goes wrong, note the area, what you pressed last, and if the sound went on. A photo of the screen helps.')]),
 ('Who made this version', [('t', '*Scott Dowdle:* ideas and testing on the MiSTer; the Claude wrangler.'), ('t', '*Claude,* an AI assistant by Anthropic: programming, maps, help pages and tests in an emulator.'), ('t', "Tools: Budfolk's Jaguar tools (atari-jaguar.com) and the rmac assembler."), ('/',), ('t', 'The original game was made by Rebellion and Atari in 1994. The title menu help and the CREDITS name the people behind it.'), ('t', 'Unofficial modification for personal use. The original game and its characters belong to their owners.')])]
def pages(z):                                              # z: size of everything, 1 = 304 wide
    f = {k: ImageFont.truetype(N + n + '.ttf', round(s * z)) for k, n, s in (('t', 'SemiCondensedMedium', 13), ('b', 'SemiCondensedBold', 13), ('h', 'Bold', 16), ('T', 'Bold', 21))}; q = lambda v: round(v * z); out = []; first = {}; step = 15
    small = {k: ImageFont.truetype(N + n + '.ttf', 13) for k, n in (('t', 'SemiCondensedMedium'), ('b', 'SemiCondensedBold'))}     # decides the line breaks of both sizes
    def new(title, more=0):
        im = Image.new('RGB', (q(W), q(H)), BACK); d = ImageDraw.Draw(im); out.append(im)
        if title: d.text((q(10), q(4)), title + (f' ({more})' if more else ''), HEAD, f['h']); d.line((q(10), q(26), q(W - 10), q(26)), LINE, max(1, q(1)))
        return im, d
    def wrap(s, wide):                                     # lines of (x, word, bold)
        L = [[]]; x = x1 = 0; bold = False; wide = round(wide / z)
        for w in s.split():
            on = bold or w.startswith('*'); bold = on and '*' not in w[1:]; w = w.replace('*', ''); n = f['b' if on else 't'].getlength(w); n1 = small['b' if on else 't'].getlength(w)
            if x1 and x1 + n1 > wide: L.append([]); x = x1 = 0
            L[-1].append((x, w, on)); gap = 4 if on else 3.4; x += n + gap * z; x1 += n1 + gap
        return L
    def lines(d, L, x, y, c=TEXT):
        for l in L: [d.text((x + a, q(y)), w, HEAD if on and c == TEXT else c, f['b' if on else 't']) for a, w, on in l]; y += step
        return y
    for title, items in G:
        im, d = new(title); first.setdefault(title.split(':')[0], len(out)); y = 31; nr = 0; part = 1; keys = [small['b'].getlength(i[1]) + 2 * i[1].count(' ') for i in items if i[0] == 'k']; col = q(min(max(keys, default=0) + 12, 140))
        for it in items:
            k = it[0]
            if k == '/': part += 1; im, d = new(title, part); y = 31; continue
            if k == 'f': p = Image.open(P / 'art/avpguide' / it[1]).convert('RGB'); s_ = min(q(W) / p.width, 1 if z == 1 else 9); p = p.resize((q(W), round(p.height * q(W) / p.width)), Image.LANCZOS); im = Image.new('RGB', p.size); im.paste(p); out[-1] = im; continue
            if k == 'p': p = Image.open(P / 'art/avpguide' / it[1]).convert('RGB'); w = q(W - 20); p = p.resize((w, round(p.height * w / p.width)), Image.LANCZOS); im.paste(p, (q(10), im.height - p.height - q(1))); continue
            if k == 'k': key = wrap('*' + it[1] + '*', col - q(4)); L = wrap(it[2], q(W - 20) - col); n = max(len(L), len(key))
            else: x = q(10) + (0 if k == 't' else q(14)); L = wrap(it[1], q(W - 10) - x); n = len(L)
            if y + n * step > H: part += 1; im, d = new(title, part); y = 31
            if k == 'k': [d.text((q(10) + a, q(y + j * step)), w, KEY, f['b']) for j, l in enumerate(key) for a, w, _ in l]; lines(d, L, q(10) + col, y); y += n * step + 3
            else:
                if k == 'b': r = q(2); cy = q(y + 9); d.ellipse((q(13) - r, cy - r, q(13) + r, cy + r), fill=KEY)
                if k == 'n': nr += 1; d.text((q(10), q(y)), f'{nr}.', KEY, f['b'])
                y = lines(d, L, x, y) + 3
    return out, first
def contents(z, first):
    f = {k: ImageFont.truetype(N + n + '.ttf', round(s * z)) for k, n, s in (('t', 'SemiCondensedMedium', 13), ('T', 'Bold', 20))}; q = lambda v: round(v * z); im = Image.new('RGB', (q(W), q(H)), BACK); d = ImageDraw.Draw(im); c = q(W / 2)
    d.text((c, q(16)), 'Alien vs Predator', HEAD, f['T'], anchor='mm'); d.text((c, q(36)), 'The Easy Version 1.0: guide', KEY, f['t'], anchor='mm'); d.line((q(10), q(48), q(W - 10), q(48)), LINE, max(1, q(1)))
    L = [(t, n + 1) for t, n in first.items() if t]; half = (len(L) + 1) // 2
    for i, (t, n) in enumerate(L): x, y = (10, 160)[i // half], 51 + i % half * 17; d.text((q(x), q(y)), {'Who made this version': 'Who made this', 'Testing still needed': 'Testing'}.get(t, t), TEXT, f['t']); d.text((q(x + 134), q(y)), str(n), KEY, f['t'], anchor='ra')
    d.text((c, q(H - 16)), 'Left, right: turn the page', DIM, f['t'], anchor='mm'); return im
if __name__ == '__main__':
    a, first = pages(1); b, two = pages(M.LARGE / W); assert len(a) == len(b) and first == two, (len(a), len(b)); a.insert(0, contents(1, first)); b.insert(0, contents(M.LARGE / W, first)); at = 8 + 32 * len(a); head = b'ODM1' + struct.pack('>HH', len(a), 0); body = b''
    for p, g in zip(a, b):
        for im, w in ((p, W), (g, M.LARGE)):
            data, (w, h, bits) = M.level(im, w, w == W, 0); assert len(data) <= M.MOST; head += struct.pack('>IIHHHH', at + len(body), len(data), w, h, bits, 0); body += data
    Path(sys.argv[1]).write_bytes(head + body); print(len(a), 'pages', len(head + body) // 1024, 'KB')
    s = Image.new('RGB', (6 * 308, (len(a) + 5) // 6 * 232), (90, 90, 90)); [s.paste(p, (i % 6 * 308, i // 6 * 232)) for i, p in enumerate(a)]; s.save(P / 'build/guide.png'); b[4].save(P / 'build/guide_large.png')
