#!/usr/bin/env python3
"""Plays the built game in jagrun without a window.  playtest.py [win] [show] [clock] [duel] [pad] [mouse] [title] [tutorial] [save] [layouts] [looks] [menus] [views] [reset] [polls] [fast] [flow] [highscores] [grounds] [demo] [demokeys] [others0..3] [sets] [tunes]   (default: all, side by side)
Pictures go to ../shots."""
import json, os, random, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
P = Path(__file__).resolve().parent.parent
JAGRUN = Path(os.environ.get('JAGTOOLS', P.parent / 'sdk/jaguar-tools')) / 'bin/jagrun'
SHOTS = P.parent / 'shots'


class Jag:
    def __init__(self, *args):
        self.p = subprocess.Popen([str(JAGRUN), str(P / 'build/jagjongg.j64'), '--agent', *args], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        self.first = json.loads(self.p.stdout.readline())
        self.sym = {}
        for _ in range(100):                       # the cartridge starts, the program is copied to memory
            self.run(5)
            if self.word('at_title') == 1: break
        assert self.word('at_title') == 1

    def do(self, c):
        self.p.stdin.write(c + '\n')
        self.p.stdin.flush()
        r = json.loads(self.p.stdout.readline())
        assert r['ok'], (c, r)
        return r

    def addr(self, s):
        if s not in self.sym:
            r = self.do('sym ' + s)
            self.sym[s] = int(next(str(v) for k, v in r.items() if k in ('addr', 'address', 'value')), 16)
        return self.sym[s]

    def mem(self, a, n):
        r = self.do(f'mem {a:X} {n}')
        return bytes.fromhex(next(v for k, v in r.items() if k in ('hex', 'data', 'bytes')).replace(' ', ''))

    def word(self, s, off=0): return int.from_bytes(self.mem(self.addr(s) + off, 4), 'big', signed=True)
    def poke(self, s, v): self.do(f'write {self.addr(s):X} {v & 0xffffffff:08X}')
    def run(self, n): self.do(f'run {n}')
    def quit(self):
        self.p.stdin.write('quit\n')
        self.p.stdin.close()
        self.p.wait()

    def left(self): return self.word('g', 4)
    def shot(self, n): self.do(f'shot {SHOTS / n}')

    def key(self, k, after=4):
        self.do('pad ' + k)
        self.run(3)
        self.do('pad none')
        self.run(after)

    def start(self):
        self.run(40)
        self.shot('01-title.png')
        self.key('b', 10)
        for _ in range(100):                        # dealing
            self.run(3)
            if self.word('pointer'):
                break
        self.run(10)


class Board:
    """the board as the game has it in memory"""
    def __init__(self, j):
        r = j.mem(j.addr('g'), 1292)
        self.ox, self.oy, self.lx, self.ly = (j.word(k) for k in ('ox', 'oy', 'lift_x', 'lift_y'))
        self.n = int.from_bytes(r[:4], 'big')
        self.x, self.y, self.z, self.face, self.alive = (r[12 + 256 * i:12 + 256 * i + self.n] for i in range(5))

    def corner(self, t): return self.ox + self.x[t] * 9 + self.z[t] * self.lx, self.oy + self.y[t] * 12 + self.z[t] * self.ly

    def top(self, px, py):
        for t in reversed(range(self.n)):
            x, y = self.corner(t)
            if self.alive[t] and x <= px < x + 18 and y <= py < y + 24:
                return t

    def spot(self, t):
        """a place where the tile can be clicked"""
        x, y = self.corner(t)
        return next((x + i, y + k) for k in (12, 6, 18, 2, 22) for i in (9, 5, 13, 2, 16) if self.top(x + i, y + k) == t)


def point(j, xy):
    j.poke('fx', xy[0] * 16)
    j.poke('fy', xy[1] * 16)
    j.run(2)


def settle(j, cond, most=60):
    for _ in range(most):
        if cond():
            break
        j.run(1)
    assert cond()
    j.run(12)


MENU = {'game': (15, 60), 'options': (60, 100), 'help': (105, 150)}      # the word, a column in its menu


def pick(j, name, row, after=30):
    """a line of a drop-down menu"""
    point(j, (MENU[name][0], 15)); j.key('b', 20)
    point(j, (MENU[name][1], 29 + 13 * row)); j.key('b', after)


def answer(j, row, after=30):
    """a line of a question"""
    point(j, (160, 95 + 13 * row)); j.key('b', after)


def dealt(j, n=144):
    j.run(20); settle(j, lambda: j.word('pointer') == 1 and j.word('board_shown') == 1 and j.left() == n, 300)


def take(j, count=1):
    for i in range(count):
        n = j.left(); done = j.word('g', 8)
        sol = j.mem(j.addr('solution'), 144)
        for t in sol[done:done + 2]: point(j, Board(j).spot(t)); j.key('b', 30)
        assert j.left() == n - 2, (n, j.left())


def scores(j):
    """layout, cheats, seconds"""
    b = j.mem(j.addr('best'), 152)
    return [(b[i], b[i + 1], b[i + 2] << 8 | b[i + 3]) for i in range(0, 152, 4) if b[i] != 127]


def saved(j):
    """the screen "Saving..." is over, the list is shown"""
    settle(j, lambda: j.word('latest') >= 0, 100); j.run(130)
    assert j.word('new_rank') == 0


def finish(j, seconds):
    """all but the last pair of the solution is taken off in memory, then that is taken"""
    n, g = j.word('g'), j.addr('g')
    sol = j.mem(j.addr('solution'), n)
    j.poke('clock', seconds * 60)
    write(j, g + 12 + 1024, bytes(1 if i in sol[-2:] else 0 for i in range(256)))
    undo = j.mem(g + 12 + 256 * 13, 228)
    write(j, g + 12 + 256 * 13, sol[:-2] + undo[n - 2:])
    write(j, g + 4, (2).to_bytes(4, 'big') + (n - 2).to_bytes(4, 'big'))
    for k in (0, 1): point(j, Board(j).spot(sol[n - 2 + k])); j.key('b', 20)
    assert j.left() == 0
    j.run(60)


def write(j, at, data):
    for i in range(0, len(data), 4):
        j.do(f'write {at + i:X} {int.from_bytes(data[i:i + 4], "big"):08X}')


def win(j):
    j.start()
    n = j.word('g')
    sol = j.mem(j.addr('solution'), n)
    faces = j.mem(j.addr('g') + 12 + 256 * 3, n)
    for i in range(0, n, 2):
        for k in (0, 1):
            point(j, Board(j).spot(sol[i + k]))
            j.key('b', 1)
            settle(j, lambda: j.word('sel') == sol[i] if k == 0 else j.left() == n - i - 2)
        assert j.mem(j.addr('g') + 12 + 256 * 3, n) == faces, 'a tile has changed'
        if i == 70:
            j.shot('04-half.png')
    j.run(40); j.shot('05-won.png')
    print('win: the whole board was cleared,', n, 'tiles; no face changed from the deal to the end')


def show(j):
    """the reward after the last pair (all others are taken off in memory)"""
    j.start()
    j.poke('clock', 754 * 60)
    n = j.word('g')
    sol = j.mem(j.addr('solution'), n)
    g = j.addr('g')

    write(j, g + 12 + 256 * 4, bytes(1 if i in sol[-2:] else 0 for i in range(256)))
    undo = j.mem(g + 12 + 256 * 5 + 256 * 8, 228)
    write(j, g + 12 + 256 * 5 + 256 * 8, sol[:-2] + undo[n - 2:])
    write(j, g + 4, (2).to_bytes(4, 'big') + (n - 2).to_bytes(4, 'big'))
    for k in (0, 1):
        point(j, Board(j).spot(sol[n - 2 + k])); j.key('b', 20)
    assert j.left() == 0
    j.run(60); point(j, (160, 150)); j.key('b', 30); assert not scores(j); j.shot('110-save.png')
    j.key('b', 20); j.shot('111-saving.png'); saved(j); j.shot('112-list.png')
    assert scores(j) in ([(0, 0, 754)], [(0, 0, 755)]), scores(j)
    j.key('b', 40); j.shot('98-what-next.png'); j.key('a', 30)
    j.run(700); assert j.word('won') == 1 and sum(Board(j).alive) == 0; j.shot('05-won-rain.png')     # it rains on, the board stays empty
    j.key('c', 30)                                                   # out of the show: Undo brings the last pair back
    assert j.left() == 2 == sum(Board(j).alive), j.left()
    for k in (0, 1):
        point(j, Board(j).spot(sol[n - 2 + k])); j.key('b', 20)
    assert j.left() == 0
    j.run(60); j.shot('05-won.png'); point(j, (160, 150)); j.key('b', 30); j.shot('98-what-next.png'); answer(j, 0, 10); j.run(20)
    settle(j, lambda: j.word('pointer') == 1 and j.left() == n, 300)
    print('show: banner and rain until a button is pressed, score saved, undo works')


def clock(j):
    """the clock: runs, stands in the break and other screens, costs, the list of best times"""
    j.start()
    c = lambda: j.word('clock')
    a = c(); j.run(120); assert 118 <= c() - a <= 122
    j.shot('51-clock.png')
    point(j, (216, 15)); j.key('b', 30); a = c(); j.run(100); assert c() == a and j.word('board_shown') == 0
    j.shot('52-pause.png')
    j.key('pause', 30); assert c() > a and j.word('board_shown') == 1
    j.key('option', 30); a = c(); j.shot('53-options.png')
    for k, name, most in (('4', 'lens_on', 2), ('5', 'view', 4), ('6', 'music_on', 2), ('0', 'sound_on', 2),
                          ('1', 'timer_on', 2), ('7', 'next_mode', 3), ('2', 'turn_choice', 8), ('3', 'speed', 3)):
        seen = [j.word(name)]
        for _ in range(most): j.key(k, 12); seen.append(j.word(name)); assert j.word('board_shown') == 0
        assert len(set(seen)) == most and seen[0] == seen[-1], (name, seen)
    point(j, (120, 43)); j.key("b", 12); assert j.word("music_on") == 0; j.key('b', 12); assert j.word('music_on') == 1
    assert c() == a
    j.key('option', 30); assert c() > a and j.word('board_shown') == 1
    for k, out in (('8', 'a'), ('option', 'a'), ('9', 'a')):
        j.key(k, 40); a = c(); j.run(60); assert c() == a, k
        j.key(out, 40); assert c() > a, k
    a = c(); j.key('1', 30); assert c() - a < 60 and j.word('cheats') == 1, 'hint cost'
    a = c(); j.key('2', 60); assert c() - a < 100 and j.word('cheats') == 16, 'mix cost'
    rows = [(0, 65), (0, 203), (0, 131), (18, 300), (3, 4000), (0, 131)] + [(5 + i, 100 + i) for i in range(20)]
    for i, (l, t) in enumerate(rows): j.do(f'write {j.addr("best") + 4 * i:X} {l << 24 | t:08X}')
    j.key('9', 40); j.shot('61-times.png')
    j.key('9', 30); j.shot('62-times-next.png')
    point(j, (60, 32)); j.key('b', 30); j.shot('63-times-click.png')
    j.key('a', 30); assert j.word('board_shown') == 1
    print('clock: runs, stands in the break, options, chooser and lists; hint and mix cost time; lists shown')


def duel(j):
    """two players: a whole game with some turns lost, the break, the end, once more, back"""
    j.run(40); j.key('2', 30); j.shot('70-duel-setup.png')
    old = j.word('turn_choice'); j.key('5', 20); assert j.word('turn_choice') == old + 1
    for _ in range(7): j.key('5', 12)
    assert j.word('turn_choice') == old == 3
    j.key('b', 10); j.run(20); settle(j, lambda: j.left() == 144, 200); j.run(60)
    j.shot('71-duel-first.png')
    P = lambda i: tuple(j.word('player', 12 * i + 4 * k) for k in range(3))
    sol = j.mem(j.addr('solution'), 144)
    turn, at = 1, 0
    while at < 144:
        assert j.word('duel') == turn and j.word('board_shown') == 0
        j.run(40); a = P(turn); point(j, Board(j).spot(sol[at])); j.key('b', 2)
        settle(j, lambda: j.word('board_shown') == 1)
        if at == 20: j.shot('72-duel-turn.png')
        if at in (30, 32, 60) and a[2] < 2:                          # too slow
            assert a == P(turn)
            j.key('pause', 20); c = j.word('clock'); j.run(60); assert j.word('clock') == c; j.key('pause', 20)
            j.poke('clock', 1790); j.run(40)
            assert P(turn) == (a[0] + 1800, a[1], a[2] + 1), (a, P(turn))
            j.shot('73-duel-slow.png')
        else:
            for t in sol[at:at + 2]: point(j, Board(j).spot(t)); j.key('b', 12)
            at += 2
            b = P(turn); assert b[1:] == (a[1] + 1, a[2]) and 10 < b[0] - a[0] < 200, (a, b)
            assert j.left() == 144 - at
            if at == 24: j.shot('74-duel-cover.png')
        turn = 3 - turn
    j.run(100); j.shot('75-duel-won.png')
    assert sum(P(i)[1] for i in (1, 2)) == 72 and P(1)[2] + P(2)[2] >= 2
    j.key('b', 40); assert j.word('duel') == 0                       # once more: the first screen
    j.key('b', 10); j.run(20); settle(j, lambda: j.left() == 144, 200); j.run(60)
    j.key('b', 30); assert j.word('board_shown') == 1 and j.word('duel') == 1 and P(1) == (0, 0, 0)
    point(j, (66, 15)); j.key('b', 30); answer(j, 0); assert j.word('duel') == 1
    point(j, (66, 15)); j.key('b', 30); answer(j, 1, 40)
    assert j.word('duel') == 0 and j.word('at_title') == 1
    print('duel: a whole game for two, slow turns lost, break, end, once more, back to the title')


def tutorial(j):
    """title: 7; every lesson, Undo when stuck; then a game, the tutorial during it, and the game goes on"""
    j.run(40); j.key('7', 60)
    count = j.word('lesson_count')
    for n in range(count):
        assert j.word('lesson') == n, (n, j.word('lesson'))
        point(j, (300, 200)); j.shot(f'3{n + 1}-lesson.png')
        size = j.word('g')
        sol = j.mem(j.addr('solution'), size)
        if n == 5:                                                   # the wrong pair, then back
            for t in (1, 2): point(j, Board(j).spot(t)); j.key('b', 20)
            assert j.left() == size - 2; j.shot('38-stuck.png')
            j.key('c', 20); assert j.left() == size
        for t in sol:
            point(j, Board(j).spot(t)); j.key('b', 20)
        assert j.left() == 0, (n, j.left())
        if n == 0: point(j, (300, 200)); j.shot('39-done.png')
        j.key('b', 30)
    assert j.word('lesson') == -1 and j.word('at_title') == 1            # it came from the title
    j.key('b', 10); dealt(j)
    sol = j.mem(j.addr('solution'), 144)
    for t in sol[:2]: point(j, Board(j).spot(t)); j.key('b', 30)
    assert j.left() == 142
    before = j.mem(j.addr('g'), 1292)
    pick(j, 'help', 0, 40); assert j.word('lesson') == 0
    point(j, (240, 15)); j.key('b', 30); assert j.word('lesson') == 1    # "Next >"
    point(j, (304, 15)); j.key('b', 40); assert j.word('lesson') == -1   # "End"
    assert j.mem(j.addr('g'), 1292) == before and j.mem(j.addr('solution'), 144) == sol
    take(j, 2); [j.key('c', 30) for _ in range(3)]; assert j.left() == 144
    print('tutorial:', count, 'lessons played, stuck and undone, a game under way is kept')


def pad(j):
    j.start()
    j.run(20)
    pos = lambda: (j.word('px'), j.word('py'))
    a = pos(); j.do('pad right'); j.run(1); j.do('pad none'); j.run(3); tap = pos()[0] - a[0]
    assert 1 <= tap <= 3, tap
    a = pos(); j.do('pad up+left'); j.run(30); j.do('pad none'); j.run(2); b = pos()
    assert a[0] - b[0] > 80 and a[1] - b[1] > 80, (a, b)
    j.do('pad down+right'); j.run(150); j.do('pad none'); j.run(2); assert pos() == (319, 237), pos()
    point(j, (160, 110)); j.shot('02-board.png')
    n = j.left()
    j.key('1', 30); a, b = j.word('hint_a'), j.word('hint_b')
    assert 255 not in (a, b)
    x, y = Board(j).corner(a)                                        # the pair blinks and stays coloured at the end
    settle(j, lambda: j.word('blink') > 0)
    seen = ''
    for _ in range(170):
        j.run(1)
        seen += str(int.from_bytes(j.mem(0x14B000 + 8, 4), 'big'))
    assert 6 <= len(re.findall('01|10', seen)) <= 10 and j.word('blink') == 0, seen
    assert j.word('back') != int(seen[-1])
    point(j, Board(j).spot(a)); j.shot('03-hint.png')
    j.key('b', 30); assert j.word('sel') == a and j.word('hint_a') == 255
    j.shot('08-selected.png')
    j.key('a', 30); assert j.word('sel') == 255
    j.key('b', 30); point(j, Board(j).spot(b)); j.key('b', 30); assert j.left() == n - 2
    j.key('c', 30); assert j.left() == n
    point(j, (172, 15)); j.key('b', 30)                             # the button Undo: nothing left to undo
    assert j.left() == n
    point(j, (142, 15)); j.key('b', 60); assert j.word('hint_a') != 255, 'button Hint'
    at = pos(); j.key('hash', 10); assert pos() != at
    j.key('2', 120); assert j.left() == n
    assert j.word('mouse_port') == -1, 'pad taken for a mouse'
    v = j.word('voice'); j.key('0', 30); assert j.word('sound_on') == 0
    j.key('hash', 10); assert j.word('voice') == v, 'sound although off'
    j.key('0', 30); j.key('hash', 10); assert j.word('sound_on') == 1 and j.word('voice') > v
    j.key('6', 30); assert j.word('music_on') == 0 and j.word('sound_on') == 1
    j.key('6', 30); assert j.word('music_on') == 1
    print('pad: free pointer, hint, select, deselect, match, undo, bar, shuffle, switches')


XR, YD = ['none', 'down', 'up+down', 'up'], ['none', 'right', 'left+right', 'left']


def mouse(j):
    """Mouse in port 1 (jagrun has no second pad; tools/mousetest.c checks port 2): the wave forms of MiSTer's
    ps2_mouse.v, one step per field."""
    j.start()
    st = [0, 0]

    def hold(extra=''):
        k = [s for s in (XR[st[0]], YD[st[1]], extra) if s and s != 'none']
        j.do('pad ' + ('+'.join(k) or 'none'))

    def move(axis, steps):
        for _ in range(abs(steps)):
            st[axis] = (st[axis] + (1 if steps > 0 else -1)) % 4
            hold()
            j.run(1)

    def click(b):
        hold(b); j.run(3); hold(); j.run(35)

    def go(x, y):
        for _ in range(4):
            dx, dy = x - j.word('px'), y - j.word('py')
            move(0, int(dx / 2)); move(1, int(dy / 2)); j.run(2)
        assert abs(j.word('px') - x) < 3 and abs(j.word('py') - y) < 3, (j.word('px'), j.word('py'), x, y)

    move(0, 12)
    assert j.word('mouse_port') == 0, 'mouse not found'
    j.run(2); x = j.word('px'); move(0, 10); j.run(2); assert j.word('px') == x + 20
    y = j.word('py'); move(1, -10); j.run(2); assert j.word('py') == y - 20
    n = j.left()
    flags = lambda: (j.word('music_on'), j.word('sound_on'))
    for y, want in ((55, (0, 1)), (68, (0, 0)), (68, (0, 1)), (55, (1, 1))):   # in the Options menu
        go(60, 15); click('a'); go(70, y); click('a'); assert flags() == want, (y, flags())
    assert j.left() == n and j.word('sel') == 255
    go(142, 15); click('a'); j.run(30)
    pair = j.word('hint_a'), j.word('hint_b')
    assert 255 not in pair
    go(*Board(j).spot(pair[0])); click('a')
    assert j.word('sel') == pair[0], (j.word('sel'), pair)
    j.shot('06-mouse.png')
    go(*Board(j).spot(pair[1])); click('a')
    assert j.left() == n - 2
    click('pause'); assert j.left() == n
    print('mouse: found, moves the right way, music, effects and hint buttons, pair taken, right click undoes')


def title(j):
    """the title its menu (mouse in port 1, found on the title screen)"""
    j.run(40)
    for i in range(1, 21):
        j.do('pad ' + XR[i % 4]); j.run(1)
    assert j.word('mouse_port') == 0
    pos = [0, 0]                                                     # steps so far on both axes

    def go(axis, name, want):
        while abs(j.word(name) - want) > 2:
            pos[axis] += 1 if j.word(name) < want else -1
            j.do('pad ' + (XR, YD)[axis][pos[axis] % 4]); j.run(1)

    def click():
        now = (XR, YD)[1][pos[1] % 4]
        j.do('pad ' + (now + '+a').replace('none+', '')); j.run(3); j.do('pad ' + now); j.run(60)
    go(1, 'py', 215)
    go(0, 'px', 270); pos[0] = 0; j.run(3); click()                  # "Best times", empty
    j.shot('60-no-times.png')
    click()                                                          # anywhere: back to the title
    assert j.word('board_shown') == 0 and j.left() == 0
    j.run(10); j.shot('50-title-0.png')
    go(1, 'py', 228); go(0, 'px', 194); pos[0] = 0; j.run(3); click(); j.shot('80-about.png')
    click(); assert j.left() == 0
    go(1, 'py', 150); click(); j.run(60)
    assert j.left() == 144 and j.word('board_shown') == 1
    print('title: best times and play by mouse')


def save(j):
    """settings come back after the power was off; a damaged chip gives the normal ones"""
    names = 'layout', 'speed', 'lens_on', 'sound_on', 'music_on', 'next_mode', 'timer_on', 'view'
    at = [j.addr(n) for n in names]
    j.quit()

    def power_on(chip, keys=''):                     # jagrun writes the chip's file at the end of a run
        pads = ','.join(f'{500 + 45 * i}:{k},{505 + 45 * i}:none' for i, k in enumerate(keys))
        cmd = [str(JAGRUN), str(P / 'build/jagjongg.j64'), '--super', '--eeprom', str(chip)]
        cmd += ['--frames', str(570 + 45 * len(keys)), '--pad', '200:b,206:none,' + pads] if keys else ['--frames', '160']
        out = subprocess.run(cmd + [x for v in at for x in ('--peek', f'{v:X},4')], capture_output=True, text=True).stdout
        mem = dict(re.findall(r'(?m)^([0-9A-F]{6}): ((?:[0-9A-F]{2} ?){4})', out))
        return tuple(int(mem[f'{v:06X}'].replace(' ', ''), 16) for v in at)

    normal = 0, 2, 1, 1, 1, 0, 1, 0
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'chip'
        assert power_on(f) == normal
        want = power_on(f, '5460')
        assert want == (0, 2, 0, 0, 0, 0, 1, 1), want
        assert power_on(f) == want, 'not kept'
        want = power_on(f, '6')
        assert want == (0, 2, 0, 0, 1, 0, 1, 1) and power_on(f) == want
        raw = f.read_bytes()

        def damaged(i):
            g = Path(d) / f'bad{i}'
            g.write_bytes(raw[:i] + bytes((raw[i] ^ 0x15,)) + raw[i + 1:])
            return power_on(g)
        with ThreadPoolExecutor(4) as ex:
            assert list(ex.map(damaged, range(4))) == [normal] * 4
    print('save: settings kept over restarts, damaged chip ignored')


def layouts(j):
    """the chooser: go back, turn pages, take a layout, play it again, any layout each game"""
    j.start(); j.run(20)
    n0 = j.mem(j.addr('solution'), 144)
    def wait(): j.run(20); settle(j, lambda: j.word('pointer') == 1, 200)
    pick(j, 'game', 2, 40); j.shot('20-chooser-1.png')
    point(j, (290, 15)); j.key('b', 40)                                 # "Back"
    assert j.mem(j.addr('solution'), 144) == n0 and j.left() == 144
    j.key('8', 40)
    point(j, (96, 15)); j.key('b', 40)                                 # ">"
    point(j, (8 + 76 * 2 + 38, 23 + 66 + 30)); j.run(3); j.shot('21-chooser-2.png')
    j.key('b', 10); wait()
    assert j.word('layout') == j.word('playing') == 12 + 6 and j.word('next_mode') == 0, j.word('layout')
    j.shot('22-chosen.png')
    first = j.mem(j.addr('solution'), 100)
    j.key('3', 10); wait()
    assert j.word('layout') == 18 and j.mem(j.addr('solution'), 100) != first, 'same layout, new deal'
    j.key('8', 40); j.key('7', 40); j.key('7', 40)                       # two pages back: from 2 to the last one
    j.shot('23-chooser-last.png')
    point(j, (160, 15)); j.key('b', 20); assert j.word('next_mode') == 1; j.key('a', 30)      # "Then: next board"
    j.key('3', 10); wait(); assert j.word('playing') == j.word('layout') == 19
    j.key('3', 10); wait(); assert j.word('playing') == j.word('layout') == 20
    j.key('8', 40); point(j, (160, 15)); j.key('b', 20); assert j.word('next_mode') == 2; j.shot('24-chooser-random.png'); j.key('a', 30)
    seen = [20]
    for _ in range(5):
        j.key('3', 10); wait(); seen.append(j.word('playing')); assert j.word('layout') == 20
    assert all(a != b for a, b in zip(seen, seen[1:])) and len(set(seen)) >= 5, seen
    a = j.word('playing'); j.key('option', 30); j.key('8', 40)            # the default board, during a game
    j.key('7', 40); [j.key('7', 40) for _ in range(j.word('layout') // 12 - 1)]; point(j, (8 + 76 + 38, 60)); j.key('b', 40)
    assert j.word('layout') % 12 == 1 and j.word('playing') == a; want = j.word('layout')
    j.key('7', 20); assert j.word('next_mode') == 0; j.shot('25-default-board.png'); j.key('a', 40)
    assert j.word('playing') == a and j.word('board_shown') == 1
    for _ in range(2): j.key('3', 10); wait(); assert j.word('playing') == want
    print('layouts: back, pages, the same board, the next one, random ones', seen, 'and the default board')


def looks(j):
    j.start()
    for i in range(1, 7):
        j.poke('layout', 11 * i); j.key('3', 220)
        j.shot(f'10-layout-{i}.png')
    print('looks: 6 other layouts shown')


def free(b, up, t):
    side = [0, 0]
    for u in up:
        if b.z[u] == b.z[t] + 1 and abs(b.x[u] - b.x[t]) < 2 and abs(b.y[u] - b.y[t]) < 2: return False
        if b.z[u] == b.z[t] and abs(b.y[u] - b.y[t]) < 2 and abs(b.x[u] - b.x[t]) == 2: side[b.x[u] > b.x[t]] = 1
    return side != [1, 1]


def pairs(b, up):
    f = [t for t in up if free(b, up, t)]
    kind = lambda t: b.face[t] if b.face[t] < 34 else 34 + (b.face[t] - 34) // 4
    return [(a, c) for a in f for c in f if a < c and kind(a) == kind(c)]


def dead_end(j):
    """play badly (in memory) until one more pair leaves no match, then take that pair in the game"""
    b = Board(j)
    for seed in range(1000):
        rnd, up, gone = random.Random(seed), set(range(b.n)), []
        while p := pairs(b, up):
            pair = rnd.choice(p); up -= set(pair); gone += pair
        if 10 < len(up) < 100: break
    g, last = j.addr('g'), gone[-2:]
    write(j, g + 12 + 256 * 4, bytes(1 if i in up or i in last else 0 for i in range(256)))
    old = j.mem(g + 12 + 256 * 13, 228)
    write(j, g + 12 + 256 * 13, bytes(gone[:-2]) + old[len(gone) - 2:])
    write(j, g + 4, (len(up) + 2).to_bytes(4, 'big') + (len(gone) - 2).to_bytes(4, 'big'))
    for t in last: point(j, Board(j).spot(t)); j.key('b', 40)
    assert j.left() == len(up), (j.left(), len(up))
    return len(up)


def menus(j):
    """drop-down menus by pad, and the question when no pair is left with all its answers"""
    j.start()
    start = j.mem(j.addr('g') + 12, 256 * 4)
    c = lambda: j.word('clock')
    point(j, (15, 15)); j.key('b', 20); a = c(); j.run(60); assert c() - a >= 58      # the board can be seen: the clock runs
    j.key('hash', 8); j.key('hash', 8); assert 40 < j.word('py') < 50
    j.shot('90-menu-game.png')
    point(j, (60, 15)); j.run(12); j.shot('91-menu-options.png')     # along the line: the next menu
    point(j, (105, 15)); j.run(12); j.shot('92-menu-help.png')
    point(j, (250, 180)); j.key('b', 20); assert j.word('sel') == 255 and j.left() == 144      # beside it: closed
    v = j.word('view'); pick(j, 'options', 0, 60); assert j.word('view') == v + 1
    point(j, (198, 15)); j.key('b', 60); assert j.word('view') == v + 2                 # the button in the menu line
    j.key('5', 60); j.key('5', 60); assert j.word('view') == v
    n = dead_end(j); j.shot('93-no-more.png')
    a = c(); j.key('2', 60); assert j.left() == n and j.word('cheats') == 15                 # mixed: there are pairs again
    b = Board(j); assert pairs(b, {t for t in range(b.n) if b.alive[t]})
    a = c(); j.key('7', 40); answer(j, 1, 60)
    assert j.left() == 144 and j.mem(j.addr('g') + 12, 256 * 4) == start and c() > a
    n = dead_end(j); j.key('c', 40); assert j.left() == n + 2                          # taken back
    j.key('7', 40); answer(j, 1, 60); n = dead_end(j); answer(j, 2, 60)  # this board again, by pointer
    assert j.left() == 144 and j.mem(j.addr('g') + 12, 256 * 4) == start
    n = dead_end(j); j.key('a', 30); assert j.left() == n                              # closed: look at the board
    j.key('1', 30); j.shot('94-hint-no-more.png'); j.key('3', 10); j.run(20)            # Hint asks again; a new game
    settle(j, lambda: j.word('pointer') == 1 and j.left() == 144, 300)
    assert j.mem(j.addr('g') + 12, 256 * 4) != start
    print('menus: opened, switched, closed; no more matches: mixed, taken back, same board, new game')


def tile_pictures(j): return b''.join(j.mem(j.addr('tiles_pix') + i, 3888) for i in range(0, 1296 * 42 * 5, 3888))


def wrong_pixels(j, pix, flip=()):
    """compares the picture on the screen with the board in memory, painted here; shadows are left out;
    flip: tiles that are there in the picture and not in memory or the other way round"""
    b, sel = Board(j), j.word('sel')
    alive = [bool(a) ^ (t in flip) for t, a in enumerate(b.alive)]
    left, up = b.lx > 0, b.ly > 0
    if sel < 255: pix = pix + b'\0' * (1296 * 42 * 7 - len(pix)); at = j.addr('tiles_pix') + 1296 * (42 * 5 + b.face[sel]); own = j.mem(at, 1296)
    want = {}
    for t in sorted((t for t in range(b.n) if alive[t]), key=lambda t: (b.z[t], (-b.x[t] if left else b.x[t]) + (-b.y[t] if up else b.y[t]))):
        x, y = b.corner(t); x -= 3 * left; y -= 3 * up
        img = own if t == sel else pix[1296 * (42 * b.z[t] + b.face[t]):][:1296]
        P = lambda c, r: img[48 * r + 2 * c:48 * r + 2 * c + 2]
        for r in range(27):
            for c in range(21):
                if (p := P(20 - c if left else c, 26 - r if up else r)) != b'\0\0': want[x + c, y + r] = p
        e = t == sel                                             # a coloured one has an edge all around
        for r in range(23 - e):
            for c in range(17 - e): want[x + (3 + e if left else 1) + c, y + (3 + e if up else 1) + r] = P(c + 1, r + 1)
        sx, sy = x - 4 if left else x + 21, y - 4 if up else y + 7
        for a in range(4):
            for k in range(24): want[sx + a, sy + k] = None
        sx, sy = x if left else x + 7, y - 4 if up else y + 27
        for a in range(14):
            for k in range(4): want[sx + a, sy + k] = None
    fb = b''.join(j.mem(0x100000 + 153600 * (1 - j.word('back')) + q, 2400) for q in range(0, 153600, 2400))
    return sum(1 for k, p in want.items() if p and fb[(k[1] * 320 + k[0]) * 2:][:2] != p), sum(p is not None for p in want.values())


def views(j):
    """the four views: every pixel of the board as painted here, and tiles can be taken in each"""
    j.start(); pix = tile_pictures(j)
    for v in range(4):
        if v: j.key('5', 60)
        assert j.word('view') == v
        point(j, (2, 236)); j.run(30); j.shot(f'95-view-{v}.png')
        bad, n = wrong_pixels(j, pix); assert not bad and n > 25000, (v, bad, n)
        sol, n = j.mem(j.addr('solution'), 144), j.left()
        for i in (0, 2, 4):
            point(j, Board(j).spot(sol[i])); j.key('b', 30); assert j.word('sel') == sol[i] and wrong_pixels(j, pix)[0] == 0, (v, i, 'selected')
            point(j, Board(j).spot(sol[i + 1])); j.key('b', 30); assert j.left() == n - i - 2 and wrong_pixels(j, pix)[0] == 0, (v, i, 'taken')
        j.shot(f'96-view-{v}-taken.png'); [j.key('c', 30) for _ in range(3)]
        assert j.left() == n and wrong_pixels(j, pix)[0] == 0
    print('views: four pictures right to the pixel, also with a tile selected, after pairs taken and brought back')


SET_X = (50, 110, 175, 255)


def sets(j):
    """the four tile sets: on the board, right to the pixel in all views; the game goes on; kept after power off"""
    j.start(); take(j, 3); keep = j.mem(j.addr('g'), 1292); first = tile_pictures(j); lens = j.mem(j.addr('lens_pix'), 4096); seen = set()
    for n in (1, 2, 3, 0, 2):
        pick(j, 'options', 4, 50); point(j, (SET_X[n], 191)); j.key('b', 50); assert j.word('tile_set') == n
        j.key('a', 40); pix = tile_pictures(j); seen.add(pix); assert (pix == first) == (n == 0)
        assert (j.mem(j.addr('lens_pix'), 4096) == lens) == (n == 0)
        point(j, (2, 236)); j.run(20); j.shot(f'140-set-{n}.png')
        for v in range(4):
            assert wrong_pixels(j, pix)[0] == 0, (n, v)
            if v == 1:                                           # selected, taken, brought back
                t = j.mem(j.addr('solution'), 144)[6:8]
                point(j, Board(j).spot(t[0])); j.key('b', 30); assert wrong_pixels(j, pix)[0] == 0, (n, 'selected')
                point(j, Board(j).spot(t[1])); j.key('b', 30); assert wrong_pixels(j, pix)[0] == 0 and j.left() == 136, n
                j.shot(f'141-set-{n}-view-1.png'); j.key('c', 30)
            j.key('5', 50)
        assert j.mem(j.addr('g'), 268 + 256 * 4) == keep[:268 + 256 * 4]
    assert len(seen) == 4
    j.run(120); chip = b''.join(j.mem(j.addr('jc_eepc'), 128)[i:i + 2] for i in range(0, 128, 2))
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'chip'; f.write_bytes(chip); k = Jag('--super', '--eeprom', str(f)); k.run(20)
        assert k.word('tile_set') == 2 and tile_pictures(k) == pix; k.shot('142-title-traditional.png'); k.quit()
    print('sets: four tile sets right to the pixel in four views, game kept, choice kept after power off')


def tunes(j):
    """all tunes are in memory as built, chosen in the menu and on the options screen, one after the other, kept"""
    h = (P / 'build/extras.h').read_text(); num = lambda n: [int(v.strip(' u'), 0) for v in re.search(n + ' (.*)', h)[1].split(',')]
    rom, at = (P / 'build/extras.bin').read_bytes(), 0x1AA000
    for a, n in zip(num('TUNE_AT'), num('TUNE_LONGS')):
        want = rom[a - 0xA00000:][:n * 4]; got = b''.join(j.mem(at + i, min(4096, n * 4 - i)) for i in range(0, n * 4, 4096))
        assert got == want; at += n * 4
    assert at < 0x1F0000, hex(at)                                # far from the stack
    j.start(); w = lambda: (j.word('tune_choice'), j.word('playing_tune'), j.word('music_on'))
    assert w() == (0, 0, 1)
    for n in (1, 2, 3): pick(j, 'options', 5, 30); assert w() == (n, n, 1)
    pick(j, 'options', 5, 30); assert w() == (4, 0, 1)
    for n in (1, 2, 3, 0, 1): j.poke('tune_end', 1); j.run(5); assert w() == (4, n, 1), (n, w())
    j.key('option', 40); j.shot('143-options-tunes.png'); point(j, (120, 51)); j.key('b', 20); assert w()[0] == 0
    j.key('6', 20); assert w()[2] == 0; point(j, (120, 51)); j.key('b', 20); assert w() == (1, 1, 1); j.key('a', 60)
    j.run(100); chip = b''.join(j.mem(j.addr('jc_eepc'), 128)[i:i + 2] for i in range(0, 128, 2))
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'chip'
        def heard(choice):                                       # what comes out of the loudspeaker on the title
            f = Path(d) / f'chip{choice}'; f.write_bytes(chip[:4] + (0xC000 | 3 | choice << 11).to_bytes(2, 'big') + chip[6:])
            out = Path(d) / f'{choice}.wav'
            subprocess.run([str(JAGRUN), str(P / 'build/jagjongg.j64'), '--super', '--eeprom', str(f), '--frames', '700', '--wav', str(out)], capture_output=True)
            import array, wave
            with wave.open(str(out)) as r: a = array.array('h', r.readframes(r.getnframes()))
            a = a[len(a) // 3:]; return round((sum(v * v for v in a) / len(a)) ** .5), max(map(abs, a)), a.tobytes()
        with ThreadPoolExecutor(4) as ex: r = list(ex.map(heard, range(4)))
    print('  loudness and peak:', [v[:2] for v in r])
    assert len({v[2] for v in r}) == 4 and all(200 < v[0] and v[1] < 32700 for v in r)
    print('tunes: four, chosen by menu and options screen, in turn, kept, each one heard')


def others(j, v):
    """the show on the title and then a game for two in this view: always the right faces; no frame left on the setup page"""
    j.run(40); j.poke('view', v); j.poke('title_time', 3); pix = tile_pictures(j)
    until(j, lambda: j.word('demo') == 1, 1500); until(j, lambda: j.left() > 0, 200); size = j.word('g'); j.run(60); sol = j.mem(j.addr('solution'), size)
    checks = 0
    while j.word('demo') == 1:
        for k in range(12):                                      # the picture is as in memory or one pair behind
            at = size - j.left()
            r = min(wrong_pixels(j, pix, f) for f in ((), sol[max(at - 2, 0):at], sol[at:at + 2]))
            if not r[0]: break
            j.run(3)
        assert r[0] == 0 or j.word('demo') == 0, (v, j.left(), r)
        checks += 1; j.run(200)
    assert checks > 5; j.poke('title_time', 60); until(j, lambda: j.word('pointer') == 1, 900)
    j.key('2', 40); frame = lambda: j.mem(0x14B018, 96)[48:64]
    before = frame(); j.key('8', 40); point(j, (8 + 76 + 38, 60)); j.run(5); assert frame() != before
    j.key('b', 40); assert j.word('layout') == 1; after = frame(); j.run(20); j.shot(f'78-setup-after-choice-{v}.png')
    point(j, (300, 230)); j.run(5); assert frame() == after
    j.key('8', 40); point(j, (8 + 38, 60)); j.key('b', 40); assert j.word('layout') == 0
    point(j, (160, 180)); j.key('b', 10); j.run(20); settle(j, lambda: j.left() == 144, 200); j.run(60)
    sol = j.mem(j.addr('solution'), 144)
    for i in range(0, 8, 2):
        j.key('b', 40); assert wrong_pixels(j, pix)[0] == 0, (v, i)
        for t in sol[i:i + 2]: point(j, Board(j).spot(t)); j.key('b', 12)
        j.run(40)
    j.key('b', 40); j.shot(f'79-duel-view-{v}.png'); assert j.left() == 136 and wrong_pixels(j, pix)[0] == 0
    print('others: view', v, '-', checks, 'pictures of the show and a game for two right to the pixel')


def others0(j): others(j, 0)
def others1(j): others(j, 1)
def others2(j): others(j, 2)
def others3(j): others(j, 3)


def reset(j):
    """* and # together: the title, from everywhere"""
    def both(n=4):
        j.do('pad star+hash'); j.run(n); j.do('pad none'); j.run(20)
        assert j.word('at_title') == 1 and j.word('board_shown') == 0 and j.word('lesson') == -1 and j.word('duel') == 0
    where = [(), ('option',), ('pause',), ('8',), ('9',), ('b',)]
    for keys in where:
        j.start(); j.run(60)
        for k in keys: j.key(k, 30)
        assert j.word('at_title') == 0
        both()
    j.start(); point(j, (15, 15)); j.key('b', 20); both()            # a menu is open
    j.key('b', 12); j.run(8); both(60)                               # while dealing
    j.key('7', 60); assert j.word('lesson') == 0; both()             # a lesson
    j.key('2', 30); j.key('b', 10); j.run(200); assert j.word('duel') == 1; both()
    j.shot('97-title-again.png')
    j.start(); assert j.left() == 144 and j.word('board_shown') == 1
    j.key('star', 20); j.key('hash', 20); assert j.word('at_title') == 0            # one alone does not
    print('reset: * and # lead to the title from', len(where) + 4, 'places')


def polls(j):
    """the mouse is read often enough on all screens, also where no tile is under the pointer: MiSTer sends up to 406
    steps per second, one in 2.46 ms"""
    entry = f"{j.addr('mouse_poll'):X}"
    worst = []

    def gaps(name):
        j.run(30); t = []
        for _ in range(500):
            j.do('step 68k 1'); t.append(int(j.do(f'until 68k {entry} 100')['tick']))
        d = sorted((b - a) / 26591 for a, b in zip(t, t[1:]))
        worst.append((round(d[-1], 2), name))
    j.run(40); gaps('title'); j.start()
    for v in range(4):
        if v: j.key('5', 60)
        for name, at in (('bar', (198, 15)), ('felt', (20, 200)), ('board', (160, 120)), ('corner', (318, 236))):
            point(j, at); gaps(f'view {v}, {name}')
    j.key('option', 30); gaps('options'); j.key('9', 60); point(j, (98, 48)); j.key('b', 3); gaps('backgrounds, painting the coat'); j.run(60); point(j, (110, 191)); j.key('b', 1); gaps('another tile set'); j.run(60); j.key('a', 30); j.key('a', 30)
    j.key('pause', 30); gaps('pause'); j.key('pause', 30)
    j.key('8', 40); gaps('layouts'); j.key('a', 30)
    point(j, (15, 15)); j.key('b', 20); gaps('menu')
    print('polls: longest time between two looks at the mouse (ms):', sorted(worst, reverse=True)[:6])
    for ms, name in worst:                                           # the title draws large pictures all the time
        assert ms < (6 if name == 'title' else 2.46), (ms, name)


def fast(j):
    """a mouse at 400 steps per second, with the pointer on the menu line, felt and tiles, in all views"""
    j.start()
    st = [0, 0]

    def step(axis, d):
        st[axis] = (st[axis] + d) % 4
        j.do('pad ' + ('+'.join(s for s in (XR[st[0]], YD[st[1]]) if s != 'none') or 'none'))
        t = tick() + 26591 * 5 // 2
        while tick() < t: j.do('step 68k 150')

    def tick(): return int(j.do('state')['tick'])
    for _ in range(12): step(0, 1)
    assert j.word('mouse_port') == 0
    bad = []
    for v in range(4):
        if v:
            j.do('pad none'); st[:] = [0, 0]; j.key('5', 60)
        for name, x, y in (('bar', 198, 15), ('felt', 20, 200), ('tiles', 130, 120)):
            point(j, (x, y)); got = []
            for axis, d in ((0, 1), (0, -1)):
                a = j.word('px'); [step(axis, d) for _ in range(40)]; j.run(2); got.append(j.word('px') - a)
            if any(abs(g - w) > 8 for g, w in zip(got, (80, -80))): bad.append((v, name, got))
    print('fast: 40 quick steps right and left; wrong:', bad)
    assert not bad


def flow(j):
    """back leads to where one came from; a game is never thrown away without a question"""
    title = lambda: j.word('at_title') == 1 and j.word('board_shown') == 0
    game = lambda: j.word('at_title') == 0 and j.word('board_shown') == 1
    j.run(40)
    for go, back in (('7', None), ('2', 'c'), ('8', 'a'), ('9', 'a'), ('option', 'a'), ('1', 'a')):       # from the title
        j.key(go, 60)
        if back: j.key(back, 40)
        else: assert j.word('lesson') == 0; point(j, (304, 15)); j.key('b', 40)
        assert title(), go
    j.shot('99-title-back.png')
    j.key('8', 40); point(j, (8 + 76 + 38, 60)); j.key('b', 10); j.run(20)                               # a layout: play it
    settle(j, game, 300); assert j.word('playing') == 1 and j.word('next_mode') == 0
    first = j.mem(j.addr('solution'), 100)
    j.key('3', 10); j.run(20); settle(j, game, 300); assert j.mem(j.addr('solution'), 100) != first       # nothing to lose
    def kept(): return j.mem(j.addr('g'), 1292), j.mem(j.addr('solution'), 144), j.word('layout'), j.word('playing')
    take(j, 2); a = kept(); c = j.word('clock')
    for go, back in (('9', 'a'), ('option', 'a'), ('pause', 'b'), ('8', 'a')):                            # from the game
        j.key(go, 40); j.key(back, 40); assert game() and kept() == a, go
    pick(j, 'help', 0, 40); assert j.word('lesson') == 0; point(j, (304, 15)); j.key('b', 40); assert game() and kept() == a
    take(j); j.key('c', 40)
    pick(j, 'help', 2, 40); j.key('b', 40); assert game() and kept() == a
    pick(j, 'game', 3, 40); assert not game()                        # two players: a turn, another board, then back
    j.key('8', 40); point(j, (8 + 38, 60)); j.key('b', 40); assert j.word('layout') == 0
    point(j, (160, 180)); j.key('b', 10); j.run(20); settle(j, lambda: j.left() == 144, 200); j.run(60); j.key('b', 40)
    assert j.word('duel') == 1; take(j); j.run(40); j.key('b', 40)
    point(j, (66, 15)); j.key('b', 30); j.shot('98-end-duel.png'); answer(j, 1, 60)
    assert game() and j.word('duel') == 0 and kept() == a and j.word('clock') - c < 3000
    take(j, 2); [j.key('c', 40) for _ in range(2)]; assert j.left() == len(a[0][12:12]) + int.from_bytes(a[0][4:8], 'big')
    for k in '37':                                                   # no, by all ways
        j.key(k, 30); j.shot(f'98-sure-{k}.png'); assert 90 < j.word('py') < 100
        j.key('b', 30); assert game() and kept()[0][4:8] == a[0][4:8]
        j.key(k, 30); j.key('a', 30); assert kept()[0][4:8] == a[0][4:8]
    n = j.left()
    j.key('8', 40); point(j, (8 + 38, 60)); j.key('b', 40); answer(j, 0, 40); assert j.left() == n and j.word('layout') == 1
    take(j); j.key('c', 40)
    pick(j, 'game', 7); j.shot('98-leave.png'); j.key('b', 30); assert j.left() == n and game()
    pick(j, 'game', 7); answer(j, 1, 60); size = j.word('g'); assert j.left() == size                    # from the start
    take(j); j.key('3', 30); answer(j, 1, 10); dealt(j, size)                                            # yes, a new one
    take(j); j.key('8', 40); point(j, (8 + 38, 60)); j.key('b', 40); answer(j, 1, 10); dealt(j); assert j.word('layout') == 0
    take(j); pick(j, 'game', 7); answer(j, 4, 40); assert title()
    j.key('b', 10); dealt(j); take(j)
    print('flow: back from everywhere to title or game, questions before a game is given up')


def highscores(j):
    """asked after each win, saved or not, all boards on the list, and still there after the power was off"""
    j.start()
    def board(i): j.key('8', 40); point(j, (8 + 76 * (i % 4) + 38, 60)); j.key('b', 10); j.run(20); settle(j, lambda: j.word('playing') == i and j.word('board_shown') == 1, 300)
    def save(): point(j, (160, 150)); j.key('b', 30); j.key('b', 20); saved(j); assert j.word('board_shown') == 0
    finish(j, 300); save(); assert scores(j)[0][:2] == (0, 0)
    j.key('b', 40); answer(j, 2, 40); point(j, (8 + 76 + 38, 60)); j.key('b', 10); j.run(20)          # what next: another layout
    settle(j, lambda: j.word('playing') == 1 and j.word('board_shown') == 1, 300)
    j.key('1', 60); finish(j, 400); save(); assert {s[0] for s in scores(j)} == {0, 1} and (1, 1) in [s[:2] for s in scores(j)]
    j.shot('113-two-boards.png'); j.key('b', 40); j.key('a', 30)
    n = len(scores(j))
    board(2); finish(j, 100); point(j, (160, 150)); j.key('b', 30); answer(j, 1, 40)                  # no, forget it
    assert len(scores(j)) == n and j.word('new_rank') == 0; j.key('a', 30)
    board(2); finish(j, 5000)                                                                         # over 68 minutes
    settle(j, lambda: len(scores(j)) == n + 1, 2200); assert (2, 0, 4095) in scores(j)                 # nobody answers: saved
    j.run(1500); assert j.word('latest') == -1 and j.word('won') == 1                                 # and on with the show
    board(3); finish(j, 200); j.do('pad star+hash'); j.run(6); j.do('pad none'); j.run(60)            # to the title: saved
    assert j.word('at_title') == 1 and len(scores(j)) == n + 2
    for i in range(12):                                                                               # more than ten on one board
        j.key('b', 10) if i == 0 else j.key('3', 10); j.run(20); settle(j, lambda: j.word('board_shown') == 1, 300)
        finish(j, 1000 - 50 * i); assert j.word('new_rank') == 2; save(); j.key('b', 40); j.key('a', 30)
    board3 = [s for s in scores(j) if s[0] == 3]; assert len(board3) == 10, board3
    j.key('9', 40); j.shot('114-ten.png')
    j.run(200); want = scores(j)
    chip = b''.join(j.mem(j.addr('jc_eepc') + 0, 128)[i:i + 2] for i in range(0, 128, 2))             # what was sent to the chip
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'chip'; f.write_bytes(chip)
        k = Jag('--super', '--eeprom', str(f)); k.run(60)
        assert scores(k) == want, (scores(k), want)
        k.quit()
    print('highscores: two boards, forgotten, saved by itself, by * and #, ten of twelve kept, all there after power off')


def grounds(j):
    """the page of backgrounds: by menu, by click, by pad; the board on each; kept after power off; settings of test-12"""
    j.start(); keep = j.mem(j.addr('g'), 1292)
    pick(j, 'options', 4, 60); j.shot('120-grounds.png'); assert j.word('ground') == 0
    seen, music = set(), j.word('music_on')
    for i in range(21):
        x, y = (8 + 62 * i + 28, 48) if i < 5 else (20 + (i - 5) % 8 * 36 + 14, 92 + (i - 5) // 8 * 28 + 10)
        point(j, (x, y)); j.key('b', 5); settle(j, lambda: j.word('painted') == i, 200); j.run(25); assert j.word('ground') == i
        seen.add(j.mem(0x180000 + 640 * 100, 2400))
        assert j.mem(0x180000, 640) == bytes.fromhex('0086') * 320 and j.mem(0x180000 + 640 * 20, 640) == bytes.fromhex('2917') * 320
        if i == 1: j.shot('121-grounds-coat.png')
        if i < 5 or i == 19:
            j.key('a', 60); assert j.word('board_shown') == 1; point(j, (2, 236)); j.run(20); j.shot(f'122-ground-{i}.png')
            pick(j, 'options', 4, 60)
    assert len(seen) == 21, len(seen)
    j.key('9', 60); assert j.word('ground') == 0
    j.key('7', 60); assert j.word('ground') == 20
    point(j, (160, 170)); j.key('b', 60); assert j.word('board_shown') == 1                        # beside them: back to the board
    assert j.mem(j.addr('g'), 1292) == keep and j.word('music_on') == music
    j.key('option', 40); j.shot('123-options.png')
    point(j, (120, 127)); j.key('b', 60); point(j, (8 + 62 * 3 + 28, 48)); j.key('b', 60); assert j.word('ground') == 3
    j.key('a', 60); assert 100 < j.word('py') < 130; j.key('a', 60); assert j.word('board_shown') == 1
    b = Board(j); take(j); j.shot('124-twilight-pair-gone.png')
    j.run(200)
    chip = b''.join(j.mem(j.addr('jc_eepc'), 128)[i:i + 2] for i in range(0, 128, 2))
    def restart(c):
        with tempfile.TemporaryDirectory() as d:
            f = Path(d) / 'chip'; f.write_bytes(c)
            k = Jag('--super', '--eeprom', str(f)); k.run(80); r = k.word('ground'), k.word('turn_choice'), k.word('next_mode'); k.quit()
            return r
    assert restart(chip)[0] == 3
    assert restart(chip[:4] + (0x5D30 | 5 | 8).to_bytes(2, 'big') + chip[6:]) == (0, 5, 1)          # as test-12 wrote it
    assert restart(chip[:4] + (0x9800 | 2 | 7 << 4).to_bytes(2, 'big') + chip[6:]) == (7, 2, 0)       # as test-13 to 15 wrote it
    assert restart(chip[:4] + (0xC000 | 31 << 4).to_bytes(2, 'big') + chip[6:])[0] == 0             # no such background
    print('grounds: 21 backgrounds clicked, board kept, menu line intact, saved, old settings read')


def until(j, cond, most, by=10):
    for n in range(0, most, by):
        if cond(): return n
        j.run(by)
    assert cond(), most


def demo(j):
    """a minute without a player: a board is taken apart and built again, then the title for a minute, then another board"""
    on = lambda: j.word('demo') == 1
    j.run(40); old = j.word('playing'); boards = []
    for turn in range(2):
        until(j, lambda: j.word('walk_img') != 0, 5000); there = j.word('walk_x')                    # off to the right
        assert j.word('pointer') == 0 and there < 20; n = until(j, on, 400); assert 150 < n and j.word('walk_img') == 0, n
        until(j, lambda: j.left() > 0, 200); j.run(40); boards.append(j.word('playing'))
        size, seen, low = j.word('g'), [], 0
        assert j.word('clock_on') == 0
        if not turn: j.shot('130-demo-start.png')
        while on():
            j.run(10); seen.append(j.left())
            if not turn and 40 < seen[-1] < 60 and not low: low = 1; j.shot('131-demo-apart.png')
            assert len(seen) < 1500
        assert 0 in seen and size in seen[seen.index(0):], (size, seen[-5:])
        until(j, lambda: j.word('walk_img') != 0, 60, 2); assert j.word('walk_x') < -250                 # in from the left
        n = until(j, lambda: j.word('walk_img') == 0, 400, 2); assert 200 < n, n
        until(j, lambda: j.word('pointer') == 1, 300)                                                 # the words are back
        assert j.word('at_title') == 1 and j.left() == 0 and j.word('playing') == old
        print('  board', boards[-1], size, 'tiles, about', len(seen) * 10, 'fields', flush=True)
        if not turn: j.poke('title_time', 58)
    assert boards[0] != boards[1]
    j.run(20); j.shot('132-demo-title-again.png')
    print('demo: two different boards, apart and together, a minute of title before each')


def demokeys(j):
    """any sign of a player ends the show; other screens are left alone; the game after it is as always"""
    on = lambda: j.word('demo') == 1
    j.run(40); old = j.word('playing'); j.poke('title_time', 5); boards = set()
    for how in ('b', 'right', 'star+hash', 'option'):
        until(j, on, 1500); until(j, lambda: j.left() > 0, 200); j.run(200); assert on(); boards.add(j.word('playing'))
        j.do('pad ' + how); j.run(5); j.do('pad none'); until(j, lambda: not on(), 90, 5); j.run(60)
        assert j.word('at_title') == 1 and j.word('board_shown') == 0 and j.left() == 0 and j.word('playing') == old, how
    assert len(boards) == 4, boards
    for stop in ('fade', 'walk'):                                # broken off on the way: the whole title at once
        until(j, lambda: j.word('pointer') == 0, 1500, 2); j.run(30)
        if stop == 'walk': until(j, lambda: j.word('walk_img') != 0, 300, 2); j.run(60)
        j.key('b', 1); until(j, lambda: j.word('pointer') == 1, 60, 2); j.run(30); j.shot(f'133-broken-off-{stop}.png')
        assert j.word('at_title') == 1 and j.word('walk_img') == 0 and j.left() == 0 and not on(), stop
    j.key('9', 60); j.run(900); assert not on() and j.word('walk_img') == 0; j.key('a', 40); assert not on()
    j.run(150); j.do('pad left'); j.run(4); j.do('pad none'); j.run(200); assert not on()             # the time starts anew
    j.key('b', 10); dealt(j); take(j, 2); j.run(500); assert j.word('playing') == old and not on()
    print('demokeys: buttons, D-pad, * and # end the show; no show elsewhere; a game after it')


if __name__ == '__main__':
    names = sys.argv[1:] or ['win', 'show', 'clock', 'duel', 'pad', 'mouse', 'title', 'tutorial', 'save', 'layouts', 'looks', 'menus', 'views', 'reset', 'polls', 'fast', 'flow', 'highscores', 'grounds', 'demo', 'demokeys', 'others0', 'others1', 'others2', 'others3', 'sets', 'tunes']
    if len(names) == 1:
        globals()[names[0]](Jag(*(['--super'] if names[0] in ('win', 'show', 'clock', 'duel', 'looks', 'layouts', 'tutorial', 'menus', 'views', 'reset', 'flow', 'highscores', 'grounds', 'demo', 'demokeys', 'others0', 'others1', 'others2', 'others3', 'sets', 'tunes') else [])))   # faster, timing not exact
    else:
        SHOTS.mkdir(exist_ok=True)
        if hasattr(os, 'sched_setaffinity'):         # all tests together on 12 threads at most
            os.sched_setaffinity(0, sorted(os.sched_getaffinity(0))[:12])
        ps = [subprocess.Popen([sys.executable, __file__, n]) for n in names]
        sys.exit(max(p.wait() for p in ps))
