<p align="center"><img src="docs/img/menu.png" width="640" alt="The menu of OverDrive: a Jaguar console, a controller and cartridges in the snow"></p>

# OverDrive

One cartridge for the **Atari Jaguar** with a menu, three new games, and a launcher for the Jaguar games on your memory card.

**Status: version 1.0.2. It runs on a real Jaguar with a GameDrive (firmware 1.15; about a dozen games from the card tried so far, also patched ones) and on a MiSTer.**

[![Demo video of OverDrive, 3 minutes 24 seconds](docs/img/demo-video.jpg)](https://www.youtube.com/watch?v=qXMXomBpBqo)

The [demo video on YouTube](https://www.youtube.com/watch?v=qXMXomBpBqo) shows it all in 3 minutes and 24 seconds.

- **JagSwarm**, a space shooter with waves, bosses, power-ups, and a captured ship to win back ([its own page](https://github.com/dowdle/jagswarm))
- **JagJongg**, mahjongg solitaire with 71 boards ([its own page](https://github.com/dowdle/jagjongg))
- **JagJongg: Four Winds**, mahjong for four against three computer players, with lessons for beginners ([its own page](https://github.com/dowdle/jagjongg-fourwinds))
- The games on your card as cartridges with labels: choose one, it is loaded and starts
- **Pause + Option**, held for 2 seconds, goes back to the menu, from the built-in games and from almost all others
- Overlays for the number pad of seven games, and a viewer for manuals
- **Patch Available**: play the regular game or a patched version. The patch is applied in memory while loading; your file is never changed.
- Scores and saves of the built-in games as files on the card; a save chip for each game from the card

| | |
|---|---|
| ![Tempest 2000 with the sign Patch Available](docs/img/patch.png) | ![The power-on picture](docs/img/power.png) |
| ![JagSwarm](docs/img/jagswarm.png) | ![Four Winds](docs/img/fourwinds.png) |

## The manual

A 24-page booklet in the style of the 1990s cartridge manuals:

- [to read on the screen](docs/overdrive-manual.pdf)
- [to print and fold](docs/overdrive-manual-print-and-fold.pdf): 6 sheets of letter paper, printed on both sides, flipped on the short edge

## What you need

- a Jaguar with a **GameDrive**, firmware 1.11 or newer (tested with 1.15), or
- a **MiSTer** with a Jaguar core that has the "GameDrive SD" card. The three built-in games also run without a card.

Load [`release/overdrive-1.0.2.j64`](release/overdrive-1.0.2.j64) as a cartridge. The file is 6 MB. With a GameDrive the first start
reads the whole card, which takes half a minute or more; later starts are quicker. New games do not show up? Press Option twice.

**No commercial games, and none of their manuals, are included or offered here.** Please do not ask for them. Use files of games you own.

## Your own card

Copy your cartridge files (`.j64`, `.jag`, `.rom` or `.bin`, not zipped) to the card, in any folder. OverDrive knows the usual games by their
file names, such as `Doom (World).j64`, and gives them a label. It writes nothing to the card but save files and its list of the games (`OVRDRIVE.LST`).

Manuals, labels and overlays are made on a PC, with Python 3, Pillow and NumPy:

    python3 overdrive/tools/manual.py FOLDER_WITH_PDFS OUTPUT_FOLDER
    python3 overdrive/tools/cardpic.py label PICTURE "Doom (World).j64"

Copy the results to the card, too. Everything else is in the [help](overdrive/help.md), the same text as in the menu (button C).

## Patches

- **AvP: The Easy Version** is built in. It needs the original *Alien vs Predator* on the card.
- **Tempest 2026** needs the original *Tempest 2000* and the patch file `tempest-2026-4MB.ips` on the card. The patch is not part of this repository.

A patch contains only what is changed, not the game. OverDrive checks that the original is the right one.

## Games without Pause + Option

Files over 5 MB, and some other versions of games than the usual ones. In Hyper Force start to play first: at its title the game itself stops
when Pause is pressed, with or without OverDrive. CD games do not work.

## What is new

**1.0.2**
- Pause + Option also works in Atari Karts and Hyper Force
- Music and effects of the menu and of JagSwarm are about half as loud, with less deep bass: on some televisions they were distorted
- The jaguar on top of the power-on cube turns with the cube
- The sounds of the power-on picture are about half as loud, too
- JagSwarm: arriving enemies stay above your ship; in the bonus stages a touch costs a ship; in the queen's beam you shoot where the ship points;
  two ships always fire together

**1.0.1**
- Finds and loads the games on a real GameDrive
- Keeps a list of the games, so later starts are quicker

## Build it

You need Python 3 with Pillow and NumPy, the Noto and Montserrat fonts, and Budfolk's Jaguar tools (<https://atari-jaguar.com/>), unpacked to
`sdk/jaguar-tools`, or anywhere else with the variable `JAGTOOLS` pointing there. The font paths in the scripts are those of Fedora. Then:

    ./build.sh          # makes overdrive/build/overdrive.j64

| Folder | |
|---|---|
| `overdrive/` | the menu, the launcher, the hotkey, the viewer; notes in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) |
| `jagswarm/`, `fourwinds/`, `jagmahjongg/` | the three games |

## Found a bug?

Please open an issue and tell us what you did, what happened, and what you play on. Reports from real Jaguars with other games or firmware are very welcome.

## How it was made

In December 2026, as a conversation between a person and an AI. **Scott Dowdle** had the ideas, decided on features and look, and tested on a MiSTer and on a real Jaguar.
**Claude**, an AI by Anthropic, did the programming, pictures, sounds and automatic tests.

## Thanks

- **KMahjongg** by the KDE Games team, for the tiles, the boards and the idea of JagJongg
- **Budfolk** for the Jaguar compilers, linker and emulator
- **RetroHQ** for the GameDrive and the description of its programming interface
- **Kitrinx** for the GameDrive support in MiSTer's Jaguar core, and the MiSTer project

## License

GNU General Public License, version 2 or (at your option) any later version; see [COPYING](COPYING). No warranty.

This is an unofficial hobby project by fans, not made, licensed or endorsed by Atari or by any of the companies whose games are named here. Atari,
Jaguar and the names of the games are trademarks of their owners. The labels, the overlays and the power-on picture were drawn for this project;
nothing is copied from the console's boot ROM.
