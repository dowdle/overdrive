# Development notes

Written along the way, one section for each test version; later sections replace earlier ones. Files are in `overdrive/`. Several tools in `overdrive/tools` need
ROM files or a copy of the card code of MiSTer's Jaguar core, which are not in this repository.

A cartridge with a menu and a set of games ("Winter 2026": three) for the Atari Jaguar: JagJongg, JagJongg: Four Winds and JagSwarm. 6 MB, all that the Jaguar
sees of a cartridge at once. The menu shares code with JagJongg: GPL-2.0-or-later.

Menu: left/right choose, B play, 6 music; a mouse works. In every game * and # lead to its title; held for 3 seconds: to the menu.

- `build.py` puts everything together; run the `build.py` of the three games first (JagJongg: `build.py cart`). The places in the cartridge are there.
- `start.s` loads the menu, `launch.s` a game; `collection.h` is the way back, included by the games (does nothing in their own cartridges).
- `gamedrive.c` looks for a GameDrive or MiSTer's imitation and shows its version. Written from the maker's description; what a real one does differently: see the end.
- `tools/tour.py 2 1 0`: a robot visits the games in the emulator.

Save chip (128 bytes): JagJongg uses all of it. The other two save nothing yet; planned: files on the GameDrive's card, for every game.

## Leaving a game, and saves (from test 3)

`*` and `#` together: the title of the game. Held for 3 seconds: the menu (this replaces anything said above).

Saves are files on the card of a GameDrive, or of MiSTer's "GameDrive SD" image: `JAGJONGG.SAV`, `4WINDS.SAV`, `JAGSWARM.SAV` (`save.h`,
`save.c`, `gamedrive.c`, `gdcall.s`). Each has two halves written in turn, so a save that breaks off leaves the one before. Without a card
only JagJongg saves, in the 128 bytes of the cartridge; with one it writes both and puts the two score lists together.
In their own cartridges Four Winds and JagSwarm use the save chip when there is no card.

Tests: `tools/gdtest.c`, `tools/savetest.c` (on the PC); `FAKE_CARD=1 python3 build.py` in all four folders, then `tools/savetour.py`
(a pretended card in memory; build again without it afterwards); `tools/chiptest.py`; `tools/tour.py`.

MiSTer's core (`rtl/gamedrive.v`) answers the install handshake with a fixed row of answers and gives its card code only once after a reset.
So only the first program fetches it; it stays at $2000 and `gd_keep()` tells the next program that it is there. `tools/mistertest.py` runs
the core's own card code in the emulator with a copy of a card image.

## Cartridges from the card, and the start of a game (test 6)

Option in the menu lists the card's files. A file from `known.h` is read into memory banks 6 to 11 and started (`import.h`, `import.s`); nothing is
written to the card but `OVRDRIVE.SAV`, which keeps the save chip's contents per game. Planned: patches applied in memory, never a patched file.

What a start needs (`launch.s`, `start.s`, `import.s`), all found the hard way: acknowledge a waiting video interrupt ($F000E2), else the GPU never
gets the bus; let the GPU, not the 68000, set the object list pointer; for foreign games also empty memory and both chips in register bank 0.
The video stays on while our own games load (`tools/jagcc` changes the toolkit's start code; mark 'OVDR' at $1FEFF8).
Tests: `tools/importtest.py`, `tools/mistertest.py`.

## The hotkey in games from the card (test 7)

Pause and Option held 2 seconds: back to the menu (`hotkey.s`, `hook_chunk()` and `hotkey_ready()` in `import.h`). While loading, the address in a game's
`move.l #routine,$100` is replaced; the code and a copy of the GameDrive's 4 KB lie in bank 11 behind the game. Games up to 5 MB.
`tools/vecscan.py` shows who sets the interrupt vector in a cartridge (vecscan), `tools/hotkeytest.py` tries the hotkey in the emulator
(hotkeysweep-test-7: 42 of the 65 games return to the menu). `tools/romsweep.py`: every game started from the menu.

## Any cartridge from the card (test 8)

Every file that begins like a cartridge ($04040404 at $400, start address at $404) can be started, not only those in `known.h`. Each has the 128 bytes of the save chip
to itself: `/XXXXXXXX.SAV`, named after the sum of the file (`chips_give()`, `chips_home()` in `import.h`; test: `tools/chipswap.py`).
AvP's program is packed, so its hotkey goes in after unpacking (fields jump, to, place, routine in `known.h`; `tools/hookcheck.py` compares what is written).
What a foreign game needs at its start (`start_cart` in `import.s`): an empty picture list where it does not write (bank 11: Cannon Fodder, Trevor McFur),
interrupts open (Zoop, Raiden), registers 0 and the stack at $4000, and cartridges of 1 or 2 MB there again behind themselves (Flip Out! compares with $A02000).
romsweep-test-8: 62 of 65 like the original; Raiden runs (alone it stays black in the emulator), Worms shows other scenes, Iron Soldier 2 sometimes hangs
in the emulator, by itself too.
The compiler takes two functions with the same name without a message: look for doubles (one_file, 2026-12-28).

Test 9: Defender 2000 has the hotkey, the same way as AvP (an entry in `known.h`: `jmp $98000` at $802172, the routine set at $A4CB4 of the unpacked program).
Look for these two places first in the other games of `no_hotkey` (vecscan has the place in RAM already).

## Sound of the games from the card (test 10)

A report from the MiSTer: most games silent (tests 8/9), all fine in the emulator. The sound chip was stopped with its interrupts on; a stopped chip still notes the
next one ("entry begun", only a reset clears it), and the next program starts with a wrong jump and all interrupts blocked. `start_cart` now switches the interrupts off first,
stops, and lets a small program take the note and clear the block; the GPU the same. The emulator does not show this.
Second cause (Zoop, also in the emulator): registers of both chips must be 0 at the start.
soundsweep-test-10: sound of all 65 games alone and from the menu (`jagrun --wav`, `tools/wavlevels.py`).

## Help and version (test 11)

Button C: the help (`help.txt` → `tools/mkhelp.py` → `help_text.h` for `help.h`, and `help.md` to read on a PC). Whatever a player should know goes into `help.txt`;
the list of games without Pause + Option there must follow `known.h`. The version is `VERSION` in `build.py`: change it for every handed-over file; it is on the title
screen and under "About". Tests: `tools/helptest.py`, `tools/helpcard.py`.

## The hotkey in (nearly) all games (test 12)

`hooks.s` ($DFD000) and `tools/mkhooks.py` (-> `hooks.h`): for 18 games the address in the instructions that write $100 is changed to $F4 in memory, and $100 stays on
our routine, which goes on to the one in $F4. Packed games: their last jump into the unpacked program goes through `hooks.s`, which changes the places there. Dino Dudes:
the hotkey after the game's routine, not before (it writes OLP at once and must not be late). Raiden has a second program after its intro. It never sets VI and needs the one
left from before, so `start_cart()` must not switch VI off. Atari Karts and Hyper Force since 1.0.2, see the end.
`start.s`: 32 nops before the GPU sets OLP: a value a stopped GPU program was loading still arrives in a register (Ruiner Pinball: list address 0, 11 of 12 returns hung).
Pause + Option also in our own three games (`collection.h`: after 1 s to the title, where they save, after 2 s to the menu). C on the page after loading: start without the hotkey.
Test the hotkey after some play, not only at the title: `hotkeytest.py ROM DIR play`. hotkeysweep-test-12: all games.
(Later: Doom was tried again with test 12 and it worked fine; cause never found.) Doom was black on a MiSTer from OverDrive (runs alone there; runs from OverDrive in the emulator). Ruled out by reading: leftover video interrupt (the core clears it
when GameDrive support is on), DIVCTRL.

## The games of the card as cartridges, overlays (test 13)

`cards.h`: at the start all folders of the card (three deep, 250 games) are read into memory at $158000; the games stand behind the built-in ones in the row, `chosen` >= GAMES.
A label is found by the FILE NAME (the sum would need the whole file): letters and digits at its start against the keys in `tools/labels.py` (`card_labels.h`), longest key first.
`labels.bin` ($D60000 in the cartridge since test 16): 66 labels + 6 plain ones, 8 bit with their own colours, large and small; five places in memory at $160000. Tom draws them (`pic8`, `pic16`
in `gfx.jc`, any size). While a file is loaded the window at $D00000 is another bank: no labels then. Games without a label: name on a plain one.
`tools/overlays.py` -> `overlays.bin` ($9A8000): nine sheets for the number pad. AtariAge lists 13 official overlays; four are of CD games (Baldies, Battlemorph, Blue Lightning, Hover
Strike UL), one of a homebrew game, Cybermorph counts twice (1 and 2 MB). Keys: from the games' manuals (Internet Archive); AvP 7 and 9 = side steps, tried in the emulator. Drawings
are our own: AtariAge's terms do not allow changing or passing on its pictures, or using them with AI. You can put your own pictures on the card: `tools/cardpic.py` -> NAME.LBL, NAME.OVL, NAME-2.OVL.
$3FF0: a sum of the file name of the game chosen last, kept by the hotkey, so the menu stands there again.
Tests: `tools/cardtest.py all|own|jump|back` (an image with short files of all games), `tools/rowtest.py` (load and start from the row). `KEEP=1 hotkeytest.py` leaves the file for `hookcheck.py`.

## The cartridge comes out again (test 14)

`take_out()` in `main.c`. $3FF0: 'W206', which game, sum of its label, 'PLAY' = was started ($3FFC, cleared at the menu's start). The hotkey brings these words back with the GameDrive's notes.
The label of a card game is put behind it at $DF8000 (`label_keep()`, `label_back()` in `cards.h`), so it is seen in the console while the card is still being read. Its sum is wrong or
the game is no longer on the card: no animation. After a reset instead of the hotkey the words are often overwritten: then the menu begins as after switching on.
Tests: `tools/returntest.py card|own|bad|gone|built`. Right after a game the menu's old values are still in memory: tests must wait for mode 1 AND step_ 0.

## Manuals; power light and label over the whole screen (test 15)

`tools/manual.py` (PDF -> `.MAN`, on a PC) and `manual.h` (the viewer), `man4`/`man8` in `gfx.jc`. `.MAN`: 'ODM1', number of pages, a table with two sizes for each page (304 and up to 560
wide), then the pages: own colours (15 or 255), place of each line, lines packed with runs. One page is in memory at $1B0000. Scrolling moves the picture (blitter, four pixels at once: steps
aside are multiples of four) and draws only what comes in. The converter cuts scans of two pages, puts the back cover at the end, keeps overlay pictures whole, leaves out empty pages.
Start of a game (`play_card()`, `power_on()`, `grow()`): the cartridge goes in, a field on its label shows the loading (`bar()`, mode 6), B: the light goes on, the label grows (`label_size()`,
last picture soft: `soft1`, `soft2`), the game starts. Back: `label_full()`, card is read, `shrink()`, light off, `take_out()`. The list of the card goes the same way (`cart_of()`).
Tests: `tools/mantest.py read|move|odd|match|nKofN` (nKofN opens every N-th manual and compares the screen with the file).

## The power-on picture (test 16)

`power.h` (`power_show()`, called at the end of `power_on()`): between the label and the game, 280 fields: a red JAGUAR with a roar, silver ATARI letters tumbling in, a turning cube with a jaguar's
head, chime, all goes away. After descriptions of the console's own picture; drawings and sounds are ours (`tools/mkpower.py`), nothing is copied from the boot ROM. A, B or C skips it.
The blitter's fill pattern must lie on a phrase: tables for `JC_GPU_pattern` are aligned by hand. `labels.bin` is now at $D60000. `importtest.py` has the same offset.
Tests: `tools/powertest.py [skip]`; sound: `jagrun build/overdrive.j64 --pad 200:b,204:none --frames 700 --wav F`, then `tools/spec.py F OUT.png`.

## Patched games (test 17)

`patch.h`: "Patch Available" on a cartridge (`patch_sign()`), B asks which version (`which_version()`, mode 11, `with_patch`). The original is read in parts of 64 KB, its sum must be in `known.h`,
the records of the .IPS are put in on the way (`pt_part()`), then all goes on as with any file: sum, hotkey, start. Nothing is written to the card. Results 7 (another original) and 8 (patch not readable).
AvP: The Easy Version: patch inside (`patches/avp-easy-1.0.ips`), loaded as 5 MB (only $FF behind $404C8A), so bank 11 is free for the hotkey; its own start code
at $BFFD90 comes after ours. Tempest 2026: `tempest-2026-4MB.ips` on the card (1.7 MB, does not fit into the cartridge); also the 6 MB and test files, cut at 4 MB (the 6 MB form was not tried).
$3FF4: the name's sum with bit 30 changed when it was the patched version. Saves: the same place as the original's.
jagc again took two globals with the same name (`patched` in hooks.h and a new one) without a message; `x ^= 1` on that name: "internal: array without decay".
A new save file on a nearly full card: the GameDrive code looks through the whole table for a free place (10 s with 450 MB in use). Card images: put a filler file in first and delete it at the end.
Tests: `tools/patchtest.py ... start|regular|wrong|broken|hooks`, `tools/patchmake.py`, `tools/returntest.py ... patched`; `hotkeytest.py` takes games over 4 MB.

`tools/avpguide.py OUT.MAN`: the guide of AvP: The Easy Version set for the screen (the text is in the script); call the result `AvP Easy.MAN`. Do not run `manual.py` over that file.

## Folders on a real GameDrive (1.0.1)

From the log of a real one (firmware 1.15, `OVRDRIVE.LOG`, written by a test version with `LOG = 1` in build.py, `log.h`): DirOpen("/Games") lists the folder itself, one entry; DirOpen("/Games/") what is
in it. MiSTer's core takes both. An entry needs about 8 fields (250 entries: half a minute). So the list is kept in `/OVRDRIVE.LST` (`index_...` in cards.h) as long as the root of the card looks the same;
Option in the list reads the card again. Tests: `tools/indextest.py`, `tools/noshort.py`.
The last 64 bytes of window 5 ($DFFFC0 to $DFFFFF) are not memory on a real GameDrive, whatever bank is there (log of test 4; banks 6 to 15 are fine otherwise). So games are loaded through window 4 (`WIN` in import.h).

## 1.0.2
Hotkey: Atari Karts (no 68000 interrupts; looked at once a field in the loop at $80428E where the 68000 waits for Tom), Hyper Force (eight places in its unpacked programs, set at $8021F0). At Hyper Force's title Pause freezes the game itself (also alone, in the emulator): the hotkey works after that.
Power-on cube: the upper side has 48 pictures of its own (`pw_top.bin`, $BD4000), laid over the 12 of the cube (`pw_rows()`).
Sound: was about 10 dB louder than Rayman or Tempest 2000 with much below 60 Hz; music and effects a little over half now, the bass at least 65 Hz; JagSwarm too.
