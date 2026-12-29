# JagJongg

Mahjongg solitaire for the Atari Jaguar, modeled after KMahjongg of the KDE project. The whole board fits on the screen
(320 x 240, tiles 18 x 24) and a magnifier shows the tile under the pointer. Every deal can be won: it is made backwards from a
solution.

## Controls

| Pad | Mouse | |
|---|---|---|
| D-pad | move | the pointer; the longer the D-pad is held, the faster |
| B | left button | take a tile, on a second one: match; also everything in the menu at the top |
| A | right button | deselect, close a menu |
| C | right button, nothing selected | undo |
| 1, 2 | Hint; Game menu | hint (-20 points), mix the tiles (-300 points) |
| 3, 7, 8 | Game menu | new game, the same board again from the start, choose a layout (71 of KMahjongg's 72; "Cat" is too wide) |
| 5 | round arrows | turn the board: seen from the next of four corners |
| 9 | Game menu | high scores |
| Pause | pause sign | break: board hidden, clock stopped, list of the buttons |
| Option | Options menu, "All options..." | options screen: music, tune, effects, default board, what New game deals (same board, next, random), tile set, background, view, magnifier, clock, pointer speed, time for a turn |
| 4, 6, 0 | Options menu | magnifier, music, effects on / off |
| *, # | | pointer to the previous / next free tile or menu line |
| * and # together | | title screen, from anywhere |

The menus Game, Options and Help open with a click; while one is open, pointing at another word opens that one. Tutorial
(seven lessons, `lessons.c`) and About are under Help; a game under way is kept.

When no pair is left the game says so and offers to mix the rest, to take moves back, to play the same board again from
the start (the clock goes on), a new game, another layout or the title screen. After a win B asks what to do next, and
"Exit this game..." in the Game menu does so at any time. A game that has begun is only given up after a question (except
with * and # together). What is opened from the title leads back to the title, what is opened in a game back to that
game, a game for two as well.

A hint blinks one matching pair. As long as only pairs of the known solution have been taken, it shows one that keeps
the board winnable.

High scores (`scores.c`) as in KMahjongg: 20 points for each tile, one for each second under 20 minutes, less 20 for a
hint and 300 for a mix; ten for each board, a tab for each board that has some. After a win the game asks whether to save
the score (without an answer it does). There is room for 38 in all, because the save chip has only 128 bytes; when it is
full, the lowest score of the board with the most entries goes. While the chip is written the game shows it ("Saving to
the cartridge", in a game "SAVE" in the place of the clock); after a score it reads the chip again to see if it was kept.

After a win a banner, a fanfare and a rain of tiles go on until a button is pressed. When nobody touches the title for a
minute, its words fade, the turtle walks off to the right and comes back from the left after the show: a board being taken apart and put together again, then the title for another minute, then the next
board; all 71 have their turn before one comes again. Any button or moving the pointer leads back to the title.

Two players take turns, one pair each, against the clock (10 to 120 s a turn, normally 30); between the turns the board
is covered. Times add up, a turn that is too slow is lost, the smaller average time per turn wins.

Backgrounds (`ground.c`): green felt, jaguar coat, ember, twilight, night sky and 16 plain colours, under Options. They are
painted by the program into a picture at $180000, no picture data in the cartridge; Tom copies it for each new board.

Four tile sets (Default, Classic, Traditional, Imperial Jade) and four tunes (or all in turn). The cartridge has 4 MB:
`build.py` puts the three other sets and tunes at $A00000; a set is copied over the one in use at `lens_pix`, the tunes
go to $1AA000 at the start. The .cof without its cartridge has one set and one tune.

Layout or random layouts, tile set, background, tune, view, magnifier, pointer speed, clock, effects and music are kept in the cartridge's save chip.

Mouse: Atari ST type, in either port, found by itself after a little movement. MiSTer: set Port 1
or Port 2 to "Mouse" in the core's menu. An Amiga mouse is wired differently and is not supported yet.

## Build

`sh build.sh cart` -> `build/jagjongg.j64` (GameDrive, MiSTer, emulators). Needs Python 3 and Budfolk's Jaguar tools,
expected in `../sdk/jaguar-tools`.

| File | |
|---|---|
| `main.c`, `mouse.c` | screens, controls, mouse (68000) |
| `game.c`, `game.h` | the rules, no Jaguar code |
| `ground.c`, `coat.h` | the backgrounds; the rosettes are made by `tools/mkcoat.py` |
| `tools/mksets.py` | the three other tile sets, `art/*_tiles.png`, `art/*_lens.png` |
| `gfx.jc` | drawing on Tom with the blitter |
| `layouts.c` | made by `tools/mklayouts.py` from KMahjongg's layouts |
| `assets/`, `art/` | made by `tools/mkart.py` from KMahjongg's default tile set (Inkscape, Pillow) |
| `sounds/`, `sounds.h` | made by `tools/mksound.py`, computed, no recordings |
| `art/music.mod`, `river.mod`, `market.mod`, `moon.mod` | made by `tools/mkmusic.py`; any ProTracker MOD can take its place |
| `reset.s` | the jump back to the title |
| `tools/sheets.py` | contact sheets of KMahjongg's tile sets and backgrounds, to choose from |
| `tools/hosttest.c` | tests of the rules on the PC (build line at its top) |
| `tools/scoretest.c` | tests of the high scores (build line at its top) |
| `tools/mousetest.c` | tests of `mouse.c` with a model of MiSTer's controller ports (build line at its top) |
| `tools/playtest.py` | plays the built game in the emulator: a full win, the pad, the mouse, saved settings, all ways between the screens and more |

## Credits and license

Tile set: Raquel Ravanini, libkmahjongg (GPL-2.0-or-later). Layouts: the KMahjongg authors (GPL-2.0-or-later). This game
therefore is GPL-2.0-or-later as well. Made with the tools and hardware notes of Budfolk's Atari Jaguar Almanac
(https://atari-jaguar.com/).

## Credits (also in the game: title screen or Help menu, "About JagJongg")

- Scott Dowdle: game layout, feature set and wrangling (of Claude); Claude (Anthropic): program, music, sounds, turtle and logo
- KMahjongg by the KDE Games team (GPL-2.0-or-later): design of the game and 71 layouts; tile pictures by Raquel Ravanini
- Shanghai (Activision): inspiration for the game for two players
- Budfolk's jaguar-tools: compilers, assembler, linker and the emulator, which contains Moira, libco, Dear ImGui and SDL3
- Inkscape, Pillow and Python for the pictures and sounds; the sources of MiSTer's Jaguar core for the mouse
