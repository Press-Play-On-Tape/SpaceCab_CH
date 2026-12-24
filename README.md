# Space Cab for CHGame

Pick up customers and fly them to the sign they ask for. The sooner you land them, the more they pay. Deliver enough and the exit opens: take the last customer out through it to reach the next level. There are 12 levels, and an editor for making your own.

This is Press Play On Tape's Pokitto game (by @Vampirics and @filmote, after the Commodore 64's Space Taxi), ported to CHGame. The Pokitto project is kept unchanged in [original/](original/). The licence is the original's, GPL v3: [LICENSE](LICENSE).

## Controls

| Button | Flying | Editor |
|---|---|---|
| LEFT / RIGHT | Steer. Not with the landing gear down | Move |
| UP / DOWN | | Move, or change a value |
| A | Thrust | Choose, or paint (hold it and move to paint a line) |
| B | Landing gear down, or up | Back. On the map, the toolbox |
| START or SELECT | Pause. On the title: sound and music, music, effects, or nothing | On the map, place the cab |

Hold START for 3 s to go back to the CHGame menu.

**The title is flown too.** Pick up the customer, then leave through the gap at the top to play, or land in the SCORES booth on the left or the editor's on the right.

**You lose a cab** by landing without the gear, landing too fast or after falling too far, or touching spikes. With no fuel left the gear goes up and stays up, so you come down hard. Running a customer over loses that fare, not a cab. Levers open the gates inside a level for a while.

## Screen layout

The Pokitto's screen was 110 × 88. CHGame's is 128 × 128, and everything is still drawn at its original size, so you see more of each level at once.

- **Playing:** the view is 128 × 120, with the status bar in the bottom 8 rows. Eleven levels are 15 tiles (120 pixels) high and only scroll sideways. Hanski's Maze is taller and scrolls both ways.
- **The status bar** is the Pokitto's, with its boxes stretched from 110 to 128 wide: score, fuel, cabs, fare, and a light for how far you have been falling (green, orange, then red).
- **The title** has five more rows of sky, to fill the screen.

## Art

Every image is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data:

```
python3 scripts/make_art.py
```

This writes [src/images/Sprites.h](src/images/Sprites.h) and [Sprites.cpp](src/images/Sprites.cpp), plus `art/sheet.png` (every picture, enlarged) so you can check the result. Then build the game again.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the PNGs are indexed in the game's 15 colours: the Pokitto's `palettePico`, with its colours 14 and 15 swapped (15 is clear here; peach is 14). Any other colour becomes the nearest of those.
- **Palette files:** `art/palette/SpaceCab.clr` is for the Mac colour picker (Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`). `SpaceCab.ase` is the same for Photoshop, Aseprite, Affinity and Pixelmator. `SpaceCab_Splash.*` hold the splash screen's colours. If you change `PAL` in `scripts/make_art.py`, run `python3 scripts/make_swatches.py` to remake them.
- **Tiles:** `Tile_*` are the levels' 8 × 8 tiles. `TileSmall_*` are the same tiles at 4 × 4, for the editor.
- **Splash screen:** the `Splash_*` pictures and the splash's animation are Regicide_CH's, with their own palette, `SPLASH_PAL`. The `Sound_*` icons are Kong-II_CH's.
- **Sets:** the pictures the game picks by number are listed in [src/images/Images.cpp](src/images/Images.cpp).

`scripts/convert_pokitto_art.py` made the first PNGs from the Pokitto's image files, pixel for pixel. It never overwrites a PNG already in `art/` unless you name it or pass `--force`, so your edits are safe. Pictures the Pokitto game had but did not draw were left in `original/`.

## Levels

Each level is a text file in [levels/](levels/): a few settings and a map, one character a tile. They are played in file name order, and `00_Title.txt` is the title screen's. The characters and settings are explained at the top of [scripts/make_levels.py](scripts/make_levels.py). After a change:

```
python3 scripts/make_levels.py
```

## Sound

CHGame has one buzzer and plays one note at a time. The Pokitto streamed recorded voices, effects and a theme from its SD card, and none of those can be played here. Instead:

- **Customers** whistle for the cab. Where they want to go is a chirp and then as many blips as the sign's number, as well as the speech bubble. Women's sounds are higher.
- **Fares, crashes and "Ouch!"** are short effects.
- **The theme** is a new tune, not the Pokitto's. It plays on the title and high score screens. The Pokitto's played during the game too, but here it would fight with the effects for the buzzer.

They are all in [src/sounds/Sounds.h](src/sounds/Sounds.h). The sound setting is saved.

## Level editor

The Pokitto kept any number of levels on its SD card, and could move, import and export them. A CHGame game has a small save, so there is room for **one level of your own**:

- The list shows the game's 12 levels and yours. You can play any of them, edit or delete yours, or edit a copy of one of the game's. The editor asks before replacing your level.
- A level is 16 to 60 tiles wide and 15 to 60 high, at most 1,200 tiles in all, with 2 to 9 signs.
- A very busy map may not fit: the editor then says it is too detailed. All 12 of the game's levels fit with room to spare.
- In a game, your level is played after level 12.

## Fixed from the Pokitto version

- Lowering the gear just above the ground sank the cab into it. It now lifts the cab.
- On levels with two signs, a customer could ask for the sign they were standing at, and the last customer did not ask for the exit.
- If the last customer was run over, or you crashed with them aboard, the next one did not ask for the exit.
- Entering initials, DOWN from A skipped Z and could show "@".
- The cab could still move and pick up customers while it was exploding, and fell while flashing before a start.
- Pausing did not stop the customers moving.
- Losing all your cabs while testing a level goes back to the editor.

The game counts frames. It runs at 60 a second here, and the Pokitto ran at about 59.

## Building

Open `SpaceCab_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This uses the board package's own compiler and settings, and writes `build/rev0/SpaceCab_CH.bin` and `build/rev1/SpaceCab_CH.bin`. A build uses about 38 KB of the 50.9 KB of flash, and 13.4 KB of the 18.4 KB of RAM.

To pack both into `build/SpaceCab_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png). `python3 scripts/make_cart.py` remakes it from the test's frames.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

This plays the game on a Mac with stand-ins for the CHGame library, in four parts at once:

- **title:** the splash, the sound settings, and both booths.
- **fly:** level 1 flown from start to exit, then every cab lost and a high score entered. The autopilot is wasteful, so its tank is topped up.
- **levels:** in all 12 levels, a customer is carried from every sign to every other, and out. The cab is put down at each sign, not flown there.
- **editor:** a level made, saved, played, replaced and deleted.

It saves a frame of each screen to `scripts/host_test/shots/`, and stops on undefined behaviour or a failed check.
