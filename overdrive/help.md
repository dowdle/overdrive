# OverDrive: help

The same text as in the menu (button C).

## What OverDrive is

```
ONE CARTRIDGE, MANY GAMES

Three games are built in:
  JagJongg      Mahjongg solitaire
  Four Winds    the full mahjong for four,
                with lessons
  JagSwarm      a space shooter

With a memory card OverDrive also starts the other
Jaguar games you have on it, and you can change
from one to the next without switching off.

The files of your games are never changed.
```

## Buttons in the menu

```
IN THE MENU
Left, right    choose a game
Up, down       jump to the next letter
B              play it
A              the game's overlay or manual
Option         the card as a list, with folders
C              this help
6              music on and off

A mouse in either port works in the menu, too:
click a cartridge to choose it, again to play.

IN THE LIST OF THE CARD
Up, down       choose
B              open a folder, load a game
A              back
C              help about these games
Option         read the card again
```

## Going back to the menu

```
Hold Pause and Option for 2 seconds. The game's
cartridge comes out of the console again.

It works in the three built-in games and in almost
all games from the card. After loading, the menu
tells you which way back a game has.

STAR AND NUMBER SIGN (* AND #)
Built-in games: a short press goes to the title of
the game, 3 seconds go back to OverDrive.
Games from the card: * and # do what the game does
with them, mostly a restart.

GAMES WITHOUT THIS WAY BACK
Use "Reset" in MiSTer's menu, or switch the
console off and on. A Jaguar has no reset button.

ON MISTER: WHICH BUTTONS?
With MiSTer's usual layout Pause is Start and
Option is Select on your pad: hold both.
* and # need buttons of their own. Set them with
"Define Jaguar buttons" in MiSTer's menu.
```

## Games without Pause + Option

```
Files over 5 MB have no way back by button: there
is no room left behind the game for it.

HYPER FORCE
Start to play first. At its title the game itself
stops when Pause is pressed, with or without
OverDrive.

PROTECTOR SPECIAL EDITION
Hold both buttons down the whole 2 seconds. After a
short press this game waits for an upload from a
computer, and only Reset or switching off helps.

OTHER VERSIONS
Other versions of a game than the usual one, and
homebrew, may or may not have it. The lines below
the console tell you after loading.
```

## Games from the card

```
They stand behind the built-in games in the menu,
from A to Z, whatever folder they are in: up to 250
games, folders up to three deep. Option shows the
card as a list instead.
Press B: the cartridge goes in and is loaded, up
to a minute. Then B turns the power on, A takes it
out again. A, B or C skips the roar and the cube.

FILES THAT WORK
Names ending in .j64 .jag .rom or .bin, up to
6 MB, as they are in the cartridge. Not in a ZIP.
Folders are fine, with up to 200 entries each.
New files are not shown? Press Option twice: once
for the list, once to read the card again.

Games that you have patched yourself can be
started like any other file.
CD games do not work.

PATCH AVAILABLE
With this sign on a cartridge OverDrive can change
the game while loading it. Press B, then choose
the regular or the patched version. The file on
the card stays as it is.

Alien vs Predator: The Easy Version is built in.
Tempest 2000: for Tempest 2026 copy its patch,
  tempest-2026-4MB.ips
to the card, too, any folder. Both need the usual
original game. The scores are kept with those of
the original game.

LABELS
OverDrive knows the usual games by their file
names, like "Doom (World).j64", and has a label for
each. Others get a plain one with their name.

YOUR OWN LABEL
On a PC, cardpic.py turns a picture into a label:
  cardpic.py label PICTURE "Doom (World).j64"
makes "Doom (World).LBL". Copy it to the card, any
folder. The part before the dot must be the same as
the game's. It goes before the built-in one.
```

## Overlays and manuals

```
OVERLAYS FOR THE NUMBER PAD
Some games came with a sheet for the controller's
number pad. Press A in the menu, or Option after
loading, to see what each key does:

  Alien vs Predator (three: left, right)
  Cybermorph          Doom
  Hover Strike        Iron Soldier
  Trevor McFur        Wolfenstein 3D

They are drawn anew, with the keys as in the games'
manuals, not pictures of the original sheets.

YOUR OWN OVERLAY PICTURES
If you have scans, cardpic.py turns them into files
for the card, for any game:
  cardpic.py overlay PICTURE "Doom (World).j64"
makes "Doom (World).OVL". A number at the end, 2 to
9, makes a further one: "Doom (World)-2.OVL".
They are shown instead of the built-in ones.

MANUALS
With its manual on the card, a game shows "manual"
beside its name: press A, then B if it has an
overlay, too.

Up, down       scroll; at the end the next page
Left, right    turn the page (large: move aside)
B              normal or large
C, Option      next page, page before
A              back

PUTTING MANUALS ON THE CARD
On a PC, manual.py turns PDF files into files that
OverDrive can show, one or a whole folder:
  manual.py "Doom.pdf"
  manual.py FOLDER OUTPUT-FOLDER
It needs Python and the poppler tools. Copy the
.MAN files (1 to 10 MB each) to the card.

The name must be the game's, "Doom (World).MAN",
or one that OverDrive knows, like "Doom.MAN".
```

## Setting up a MiSTer

```
1. On a PC make a card image: a file ending in
   .img or .vhd, formatted FAT16 or FAT32.
   (Not exFAT. Very small ones become FAT12,
   which does not work: take 64 MB or more.)
2. Copy your games into the image.
3. Copy the image and the OverDrive file to MiSTer.
4. In the Jaguar core choose the image under
   "GameDrive SD".
5. Load the OverDrive file.

The bottom line of the menu then says
"GameDrive ..., card found".
```

## With a Jaguar GameDrive

```
Copy the OverDrive file and your games to the
GameDrive's memory card and start OverDrive from
the GameDrive's own menu. Its firmware must be
1.11 or newer.

The first start reads all of the card, which takes
half a minute or more. Later starts are quicker.

Without a GameDrive the three built-in games work
as well. Then only JagJongg keeps its scores.
```

## Scores and settings

```
The scores of every game are kept apart on the
card, so none can overwrite another's:

JAGJONGG.SAV  4WINDS.SAV  JAGSWARM.SAV
              the built-in games
OVRDRIVE.SAV  OverDrive's own; Tempest 2000 and
              Alien vs Predator are in it, too
5DBD43E5.SAV  names like this: one for each other
              game from the card

BEFORE YOU SWITCH OFF
After a game from the card go back to the menu
once. That is when its scores go to its file.

KEEPING A COPY
The .SAV files can be copied on a PC.

BEGINNING ANEW
Delete the .SAV file of a game and it starts like
a new cartridge. Leave OVRDRIVE.SAV alone.

If a file cannot be written, OverDrive tells you
and does not start the game.
```

## JagJongg

```
Clear the board: take pairs of equal tiles that are
free on the left or the right.

D-pad  pointer             B  take a tile
A      let go, close       C  undo
1      hint                2  mix the tiles
3      new game            7  same board again
8      layouts             9  high scores
5      turn the board      4  magnifier
6, 0   music, effects      *, #  next free tile

Pause   break, with a list of the buttons
Option  tiles, backgrounds, clock and more
A mouse works. MiSTer: set Port 1 or 2 to Mouse.
```

## JagJongg: Four Winds

```
The full mahjong for four players, by Hong Kong
rules. New to it? Begin with "Learn to play".

Left, right   choose a tile
B             throw it, or yes
A             no, or back
C             the coach: what would be good now?
Option        options (Pause, too)
6             music on and off
* and #       the title

A mouse works: click to choose, right button is A.
```

## JagSwarm

```
Shoot the hive before it gets you.

D-pad         fly
B             fire (A and C, too)
Pause         break
6             music on and off
* and #       the title

The queen can catch your ship with her beam. Shoot
her while she attacks to win it back: then you fly
two. Do not hit the captured ship!
```

## If something goes wrong

```
"NO CARD" IN THE BOTTOM LINE
MiSTer: choose the image under "GameDrive SD", then
Reset. Is it FAT16 or FAT32?

"NOT A CARTRIDGE"
The file does not begin like a Jaguar cartridge.
It may be damaged, packed or a CD game.

"THE GAMEDRIVE'S MEMORY DID NOT TAKE IT"
Reset, or switch off and on, and try once more.

A GAME STAYS BLACK OR BEHAVES ODDLY
On the page after loading press C, not B: that
starts it without the Pause + Option hotkey.

Start the same file without OverDrive. If it does
the same there, it is not OverDrive.

Iron Soldier 2 now and then hung in our tests on a
PC, also without OverDrive.

BUTTONS DO NOTHING ON MISTER
"Define Jaguar buttons" in its menu, and Port 1
set to Pad under "Input Options".
```

## About

```
OverDrive, "Winter 2026"
Version 1.0.2

Free software: GPL, version 2 or later, as is
JagJongg. The layouts of JagJongg come from
KMahjongg.

The other games on your card belong to their
makers. OverDrive contains none of them.
```
