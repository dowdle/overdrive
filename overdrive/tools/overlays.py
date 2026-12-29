#!/usr/bin/env python3
"""tools/overlays.py -> build/overlays.bin, card_overlays.h: a sheet for the number pad for each game that was sold with one. Which key does what is
from the games' manuals; the sheets themselves are drawn here, none is a copy. Each: 256 colours (words), then 224 x 172 bytes."""
import math, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.dont_write_bytecode = True; sys.path.insert(0, str(Path(__file__).resolve().parent))
from labels import mix, word16, FONT, P, B, T
W, H, Z = 224, 172, 4; pi = math.pi
def icon(d, n, x, y, c, k=1.0):                            # about 24 x 11 around x, y
    e = 'x'; o = lambda a, b, r, q=None, f=c: d.ellipse(((x + a - r) * Z, (y + b - (q or r)) * Z, (x + a + r) * Z, (y + b + (q or r)) * Z), fill=f); p = lambda *q, f=c: d.polygon([((x + a) * Z, (y + b) * Z) for a, b in q], fill=f); l = lambda *q, w=1.4, f=c: d.line([((x + a) * Z, (y + b) * Z) for a, b in q], fill=f, width=int(w * Z), joint='curve'); arc = lambda a, b, r, s, t, w=1.4: d.arc(((x + a - r) * Z, (y + b - r) * Z, (x + a + r) * Z, (y + b + r) * Z), s, t, fill=c, width=int(w * Z))
    if n == 'shotgun': l((-3, -1), (11, -1), w=1.6); l((0, 1), (7, 1), w=1.8); p((-3, -2), (-3, 1), (-10, 4), (-11, 1))
    elif n == 'rifle': p((-10, -2), (5, -2), (5, 1), (0, 1), (-1, 4), (-4, 4), (-4, 1), (-10, 2)); l((5, -.8), (11, -.8))
    elif n == 'chain': [l((-1, v), (11, v), w=1) for v in (-2.6, -.6, 1.4)]; p((-9, -4), (0, -4), (0, 3), (-9, 3))
    elif n == 'smart': p((-10, -3), (3, -3), (3, 0), (-3, 0), (-4, 4), (-7, 4), (-7, 0), (-10, 1)); l((3, -1.6), (11, -1.6), w=1.8); l((3, -1), (5, 4), w=1)
    elif n == 'flame': p((-10, -2), (-1, -2), (-1, 1), (-5, 1), (-6, 4), (-8, 4), (-8, 1), (-10, 1)); p((0, -.5), (5, -4), (6, -1.5), (11, -3), (8, 0), (11, 3), (6, 1.5), (5, 3.5))
    elif n == 'pistol': p((-6, -3), (7, -3), (7, 0), (-1, 0), (-2, 4), (-6, 4), (-5, 0))
    elif n == 'left': p((-9, 0), (-1, -5), (-1, -2), (9, -2), (9, 2), (-1, 2), (-1, 5))
    elif n == 'right': p((9, 0), (1, -5), (1, -2), (-9, -2), (-9, 2), (1, 2), (1, 5))
    elif n == 'up': p((0, -5), (7, 1), (3, 1), (3, 5), (-3, 5), (-3, 1), (-7, 1))
    elif n == 'down': p((0, 5), (7, -1), (3, -1), (3, -5), (-3, -5), (-3, -1), (-7, -1))
    elif n == 'cockpit': l((-10, 4), (-5, -4), (5, -4), (10, 4), (-10, 4)); l((0, -4), (0, 4), w=1)
    elif n == 'map': p((-9, -3), (-3, -5), (3, -3), (9, -5), (9, 3), (3, 5), (-3, 3), (-9, 5)); l((-3, -5), (-3, 3), w=.8, f=(0, 0, 0)); l((3, -3), (3, 5), w=.8, f=(0, 0, 0))
    elif n == 'stick': l((-10, 4), (10, -4), w=1.6); p((10, -4), (5, -4), (8, 0)); p((-10, 4), (-5, 4), (-8, 0))
    elif n == 'cannon': p((-10, 0), (-4, -4), (3, -4), (3, 1), (-4, 4)); l((3, -1.5), (11, -1.5), w=2.6)
    elif n == 'disk': arc(0, 0, 5, 0, 360, 2); o(0, 0, 1.4)
    elif n == 'blade': l((-10, -2), (9, -4), w=1.4); l((-10, 2), (9, 0), w=1.4); p((-10, -4), (-6, -4), (-6, 4), (-10, 4))
    elif n == 'cross': p((-1.8, -5), (1.8, -5), (1.8, 5), (-1.8, 5)); p((-5, -1.8), (5, -1.8), (5, 1.8), (-5, 1.8))
    elif n == 'eye': p((-10, 0), (-4, -4), (4, -4), (10, 0), (4, 4), (-4, 4)); o(0, 0, 2.8, f=(0, 0, 0)); o(0, 0, 1)
    elif n == 'burst': p(*[((10 if i % 2 else 4) * math.cos(i * pi / 9), (5.4 if i % 2 else 2.4) * math.sin(i * pi / 9)) for i in range(18)])
    elif n == 'target': arc(0, 0, 4, 0, 360, 1); l((-7, 0), (-1.5, 0), w=1); l((1.5, 0), (7, 0), w=1); l((0, -5.6), (0, -1.5), w=1); l((0, 1.5), (0, 5.6), w=1)
    elif n == 'cycle': arc(0, 0, 4.4, 40, 330, 1.4); p((2, -5), (7, -2.6), (2.6, .4)); o(0, 0, 1.2)
    elif n == 'note': l((-2, 3), (-2, -5), (5, -5), (5, 2), w=1.3); o(-4, 3.4, 2.3, 1.7); o(3, 2.4, 2.3, 1.7)
    elif n == 'fist': d.rounded_rectangle(((x - 6) * Z, (y - 4) * Z, (x + 6) * Z, (y + 5) * Z), 3 * Z, fill=c); [l((v, -3.5), (v, 0), w=.7, f=(0, 0, 0)) for v in (-3, 0, 3)]
    elif n == 'rocket': p((-7, -2), (5, -2), (11, 0), (5, 2), (-7, 2)); p((-10, -4.5), (-4, -2), (-4, 2), (-10, 4.5), (-8, 0))
    elif n == 'plasma': [o(v, 0, r) for v, r in ((-8, 1.4), (-3, 2.4), (5, 4.2))]
    elif n == 'radar': arc(0, 0, 5, 0, 360, 1); arc(0, 0, 2.4, 0, 360, .8); l((0, 0), (3.6, -3.6), w=1.2)
    elif n == 'camera': p((-8, -4), (3, -4), (3, 4), (-8, 4)); p((4, -1), (9, -4), (9, 4), (4, 1))
    elif n == 'magnet': arc(-1, 0, 4, 90, 270, 2.6); l((-1, -2.8), (6, -2.8), w=2.4); l((-1, 2.8), (6, 2.8), w=2.4)
    elif n == 'tracer': l((-9, 4), (-4, -4), (1, 4), (6, -4), (9, 0)); o(9, 0, 1.8)
    elif n == 'beam': p((-10, -1), (10, -4.6), (10, 4.6), (-10, 1))
    elif n == 'ring': arc(0, 0, 5, 0, 360, 1.6); p((-2, -2), (3, 0), (-2, 2))
    elif n == 'bolt': p((2, -5.6), (-5, 1), (-.6, 1), (-2, 5.6), (5, -1), (.6, -1))
    elif n == 'shield': p((-5, -5), (5, -5), (5, 0), (0, 5.6), (-5, 0))
    elif n == 'ship': p((9, 0), (-7, -5), (-4, 0), (-7, 5))
    elif n == 'save': d.rounded_rectangle(((x - 5) * Z, (y - 5) * Z, (x + 5) * Z, (y + 5) * Z), Z, fill=c); p((-3, -5), (3, -5), (3, -1.6), (-3, -1.6), f=(0, 0, 0)); p((-3, 1), (3, 1), (3, 5), (-3, 5), f=(0, 0, 0))
    elif n == 'shoulder': o(0, 0, 5, 4); l((4, 0), (10, 0), w=2.4)
    elif n == 'hip': p((-5, -4), (5, -4), (3, 5), (-3, 5))
    elif n == 'hand': p((-3, 0), (4, 0), (3, 5), (-2, 5)); [l((v, 1), (v, -4.6), w=1.5) for v in (-2.2, .4, 3)]; l((-3, 2), (-6, -1), w=1.5)
    elif n == 'gear': o(0, 0, 4); [l((2 * math.cos(v * pi / 4), 2 * math.sin(v * pi / 4)), (5.6 * math.cos(v * pi / 4), 5.6 * math.sin(v * pi / 4)), w=1.8) for v in range(8)]; o(0, 0, 1.6, f=(0, 0, 0))
R = {'*': ('', 'Reset *+#'), '#': ('', 'Reset *+#')}
def side(a='Step left', b='Step right'): return {'7': ('left', a), '9': ('right', b), '8': ('map', 'Map')}
# name as in labels.py, title, second line, plate, frame and icon colour, keys, the other buttons (two lines for the console's print)
O = [
 ('Alien vs Predator', 'ALIEN VS PREDATOR', 'Marine', (16, 26, 20), (120, 220, 130), {'1': ('shotgun', 'Shotgun'), '2': ('rifle', 'Pulse rifle'), '3': ('flame', 'Flame thrower'), '4': ('smart', 'Smart gun'), **side(), **R}, 'A: doors, use   B: attack', 'C + left, right: step aside'),
 ('Alien vs Predator', 'ALIEN VS PREDATOR', 'Alien', (26, 16, 34), (190, 140, 240), {**side(), **R}, 'A: claw, doors   B: bite   C: tail', 'Option + left, right: step aside'),
 ('Alien vs Predator', 'ALIEN VS PREDATOR', 'Predator', (36, 12, 10), (255, 130, 80), {'1': ('stick', 'Combi stick'), '2': ('cannon', 'Shoulder gun'), '3': ('disk', 'Smart disk'), '4': ('blade', 'Wrist blade'), '5': ('cross', 'Health pack'), '6': ('eye', 'Vision filter'), **side(), **R}, 'A: doors   B: attack   Option: invisible', 'C + left, right: step aside'),
 ('Cybermorph', 'CYBERMORPH', '', (8, 20, 40), (110, 240, 190), {**{k: ('burst', 'Super weapon') for k in '123'}, '4': ('target', 'Cross-hair'), '5': ('up', 'Forward view'), '6': ('cockpit', 'Cockpit view'), '7': ('left', 'Left view'), '8': ('down', 'Rear view'), '9': ('right', 'Right view'), '0': ('note', 'Music'), **R}, 'A: forward   B: fire   C: brake, back', 'Option: next weapon'),
 ('Doom', 'DOOM', '', (40, 8, 4), (255, 170, 60), {'1': ('fist', 'Fist'), '2': ('pistol', 'Pistol'), '3': ('shotgun', 'Shotgun'), '4': ('chain', 'Chain gun'), '5': ('rocket', 'Rockets'), '6': ('plasma', 'Plasma rifle'), '7': ('burst', 'BFG 9000'), '9': ('map', 'Map'), **R}, 'A: faster   B: fire   C: use, step aside', 'Option: menu'),
 ('Hover Strike', 'HOVER STRIKE', '', (40, 22, 10), (255, 200, 90), {'1': ('rocket', 'Launch'), '2': ('target', 'Lock on'), '3': ('rocket', 'Launch'), '4': ('radar', 'Radar, compass'), '5': ('cycle', 'Next target'), '6': ('radar', 'Radar, compass'), '7': ('camera', 'Outside view'), '8': ('gear', 'Move camera'), '9': ('camera', 'Outside view'), '0': ('note', 'Music'), **R}, 'A: faster   B: fire   C: brake', 'Option: next weapon   A+C + down: reverse'),
 ('Iron Soldier', 'IRON SOLDIER', '', (22, 26, 34), (170, 190, 220), {'1': ('shoulder', 'Right shoulder'), '2': ('gear', 'Adv. controls'), '3': ('shoulder', 'Left shoulder'), '4': ('hip', 'Right hip'), '6': ('hip', 'Left hip'), '7': ('hand', 'Right hand'), '9': ('hand', 'Left hand'), **R}, 'A + up, down: walk   B: fire', 'C: look around faster   Option: change hands'),
 ('Trevor McFur in the Crescent Galaxy', 'CRESCENT GALAXY', '', (26, 8, 50), (255, 210, 110), {'1': ('magnet', 'Magnet'), '2': ('tracer', 'Tracer'), '3': ('beam', 'Beam'), '4': ('burst', 'Flash'), '5': ('rocket', 'Missile'), '6': ('ring', 'Ring'), '7': ('bolt', 'Bolt'), '8': ('shield', 'Shield'), '9': ('ship', 'Cutter'), '0': ('note', 'Title music')}, 'A: bomb   B: fire   C: special weapon', 'Option: next special weapon'),
 ('Wolfenstein 3D', 'WOLFENSTEIN 3D', '', (20, 24, 44), (240, 90, 70), {'1': ('save', 'Save game 1'), '2': ('save', 'Save game 2'), '3': ('save', 'Save game 3'), '5': ('map', 'Map'), '0': ('note', 'Music'), **R}, 'A: faster   B: fire   C: open, step aside', 'Option: next weapon')]
def sheet(o):
    _, title, sub, plate, hot, keys, *_ = o; im = Image.new('RGB', (W * Z, H * Z), plate); d = ImageDraw.Draw(im); m = Image.new('L', im.size); big = ImageFont.truetype(FONT['m'], (12 if sub else 13) * Z); mid = ImageFont.truetype(FONT['s'], 11 * Z); cap = ImageFont.truetype(FONT['s'].replace('Black', 'Bold'), int(9.4 * Z)); num = ImageFont.truetype(FONT['s'], 9 * Z)
    r = lambda a, b, c, e, q, f, **k: d.rounded_rectangle((a * Z, b * Z, c * Z - 1, e * Z - 1), q * Z, fill=f, **k)
    for y in (46, 116): r(0, y, W, y + 16, 5, mix(plate, (255, 255, 255), .16)); ImageDraw.Draw(m).rounded_rectangle((0, y * Z, W * Z - 1, (y + 16) * Z - 1), 5 * Z, fill=255)                                     # the tabs that hold it in the controller
    r(8, 0, W - 8, H, 6, mix(plate, (255, 255, 255), .25)); r(9, 1, W - 9, H - 1, 5, plate); r(13, 5, W - 13, H - 5, 4, None, outline=mix(plate, hot, .55), width=Z)
    d.text((W * Z / 2 - (d.textlength(sub, mid) / 2 + 3 * Z if sub else 0), 15 * Z), title, font=big, fill=(250, 250, 250), anchor='mm')
    if sub: d.text((W * Z / 2 + d.textlength(title, big) / 2 + 3 * Z, 15.5 * Z), sub, font=mid, fill=hot, anchor='mm')
    for i, k in enumerate('123456789*0#'):
        x, y = 46 + i % 3 * 66, 32 + i // 3 * 35; on = k in keys; n, text = keys.get(k, ('', '')); r(x - 23, y - 8, x + 23, y + 10, 8, mix(plate, (0, 0, 0), .55)); r(x - 23, y - 9, x + 23, y + 8.6, 8, mix(plate, (255, 255, 255), .88 if on else .22)); ink = mix(plate, (0, 0, 0), .35) if on else mix(plate, (255, 255, 255), .5)
        d.text(((x - (15 if n else 0)) * Z, (y + (2.6 if k == '*' and not n else 0)) * Z), k, font=num if n else ImageFont.truetype(FONT['s'], 13 * Z), fill=ink, anchor='mm')
        if n: icon(d, n, x + 5, y, ink)
        d.text((x * Z, (y + 16.4) * Z), text, font=cap, fill=hot if on else (0, 0, 0), anchor='mm')
    ImageDraw.Draw(m).rounded_rectangle((8 * Z, 0, (W - 8) * Z - 1, H * Z - 1), 6 * Z, fill=255); out = np.asarray(m.resize((W, H), Image.BOX)) < 128; a = np.asarray(im.resize((W, H), Image.LANCZOS)).copy(); a[out] = plate
    q = Image.fromarray(a).quantize(255, Image.Quantize.MEDIANCUT, dither=0); pal = np.array(q.getpalette()[:765] + [0] * 765)[:765].reshape(255, 3); b = np.where(out, 0, np.asarray(q) + 1).astype('u1')
    return np.concatenate([[0], word16(pal)]).astype('>u2').tobytes() + b.tobytes(), Image.fromarray(np.where(out[..., None], (20, 24, 60), np.asarray(q.convert('RGB'))).astype('u1'))
if __name__ == '__main__':
    r = [sheet(o) for o in O]; (B / 'overlays.bin').write_bytes(b''.join(x for x, _ in r))
    (P / 'card_overlays.h').write_text('/* made by tools/overlays.py */\n' + f'#define OVL_W {W}\n#define OVL_H {H}\n#define OVL_SIZE {512 + W * H}u\n#define OVERLAYS {len(O)}\nstatic const char *const overlay_text[OVERLAYS][2] = {{\n' + ',\n'.join(f'    {{ "{o[6]}", "{o[7]}" }}' for o in O) + ' };\n/* the label each belongs to */\nstatic const uint8_t overlay_label[OVERLAYS] = { ' + ', '.join(str([t[0] for t in T].index(o[0])) for o in O) + ' };\n')
    s = Image.new('RGB', (3 * (W + 6), 3 * (H + 6)), (20, 24, 60)); [s.paste(p, (i % 3 * (W + 6), i // 3 * (H + 6))) for i, (_, p) in enumerate(r)]; s.resize((s.width * 2, s.height * 2), 0).save(B / 'overlays.png'); print(len(r), 'overlays,', sum(len(x) for x, _ in r) // 1024, 'KB')
