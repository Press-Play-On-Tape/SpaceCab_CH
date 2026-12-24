#!/usr/bin/env python3
"""Builds src/images/Sprites.h and Sprites.cpp, the art of Space Cab on CHGame.

    python3 scripts/make_art.py            (from the sketch folder)

Every picture is a PNG in art/, named as the game names it (art/Pause.png is
Images::Pause), at the size it appears on the 128 x 128 screen. Edit them
freely and run this again. A PNG may be indexed in the game's palette (PAL
below, index 15 = clear: what scripts/convert_pokitto_art.py writes) or
RGB(A): RGB(A) colours go to the nearest palette colour, and see-through
pixels, or magenta (255, 0, 255), to clear.

Three kinds:
  - Tile_*.png (8 x 8) and TileSmall_*.png (4 x 4) are the level's tiles and
    the editor's: solid blocks, stored as plain pixels so a screenful draws
    quickly. Clear is black in them. Their order is TILES and SMALL below,
    which is the order of the tile numbers in src/utils/Constants.h.
  - Splash_*.png (Regicide's: the Press Play On Tape splash of the CHGame
    ports) are drawn in SPLASH_PAL, which the game loads while it shows them.
  - Everything else is a sprite in CHGame's span4 format (sprite4(): w, h,
    then each row's runs, colour 15 = clear). The sets the game picks from by
    number are in src/images/Images.cpp, by hand.

art/sheet.png is a preview of them all, 4x.
"""

import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
SHEET = "sheet.png"

CLEAR = 15

# The game's palette: the Pokitto's palettePico (PICO-8's colours), with 14 and
# 15 changed places: 15 is clear here (the Pokitto's clear was 14), so the
# Pokitto's 15, peach, is 14. The same colours as Palettes::Game in src/utils/Palettes.h.
PAL = [(0, 0, 0), (29, 43, 83), (126, 37, 83), (0, 135, 81), (171, 82, 54), (95, 87, 79), (194, 195, 199),
       (255, 241, 232), (255, 0, 77), (255, 163, 0), (255, 236, 39), (0, 228, 54), (41, 173, 255),
       (131, 118, 156), (255, 204, 170), (255, 0, 255)]

# The splash screen's own colours (Scrambler's, from Dark Trails), as Palettes::Splash.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]

# The tiles, by tile number (src/utils/Constants.h), then the extra pictures (TILE_* there).
TILES = ["Empty", "Platform", "Edge", "Water", "Sign", "Gate", "Metal", "Shade", "Rocks", "Bricks", "Grass", "Fuel_4",
         "Sand", "SpikeUp", "SpikeDown", "Lever", "GateUpright", "LeverPulled",
         "Water_Alt", "Fuel_1", "Fuel_2", "Fuel_3", "Fuel_4", "Stars_1", "Stars_2", "Stars_4", "Stars_3"]
SMALL = ["Empty", "Platform", "Edge", "Water", "Sign", "Gate", "Metal", "Shade", "Rocks", "Bricks", "Grass", "Fuel",
         "Sand", "SpikeUp", "SpikeDown", "Lever", "GateUpright", "LeverPulled"]


def palette_of(name):
    return SPLASH_PAL if name.startswith("Splash_") else PAL


def load_png(path, pal):
    im = Image.open(path)
    if im.mode == "P":
        p = im.getpalette() or []
        if len(p) >= 45 and [tuple(p[i * 3:i * 3 + 3]) for i in range(15)] == pal[:15]:
            return [[im.getpixel((x, y)) & 15 for x in range(im.width)] for y in range(im.height)]
    im = im.convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            if p[3] < 128:
                cache[p] = CLEAR
            else:
                cache[p] = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span4(pixels):
    """w, h, then per row: the number of runs, then each run as (length - 1) << 4 | colour."""
    h = len(pixels)
    w = len(pixels[0]) if h else 0
    out = [w, h]
    for row in pixels:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        out.append(len(runs))
        out += runs
    return out


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


def tile_words(name, size):
    """A tile's rows as words: the leftmost pixel in the low 4 bits, as the framebuffer has them."""
    path = ART / f"{name}.png"
    if not path.exists():
        sys.exit(f"art/{path.name} is missing: every tile is needed")
    px = load_png(path, PAL)
    if len(px) != size or len(px[0]) != size:
        sys.exit(f"art/{path.name} is {len(px[0])} x {len(px)}: it must be {size} x {size}")
    return [sum((0 if c == CLEAR else c) << (4 * i) for i, c in enumerate(row)) for row in px]


def main():
    pngs = sorted(p for p in ART.glob("*.png") if p.name != SHEET)
    skipped = [p.name for p in pngs if not p.stem.isidentifier()]
    if skipped:
        print("skipped (not a C name): " + ", ".join(skipped))
    pngs = [p for p in pngs if p.stem.isidentifier()]
    if not pngs:
        sys.exit("no PNGs in art/")

    pictures = [(p.stem, load_png(p, palette_of(p.stem))) for p in pngs]
    sprites = [(n, px) for n, px in pictures if not n.startswith(("Tile_", "TileSmall_"))]

    h = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", "#pragma once", "",
         "#include <stdint.h>", "", "namespace Images {", ""]
    cpp = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", '#include "Sprites.h"', "",
           "namespace Images {", ""]
    total = 0
    for name, px in sprites:
        data = span4(px)
        total += len(data)
        h.append(f"    extern const uint8_t {name}[];{' ' * max(1, 28 - len(name))}// {len(px[0])} x {len(px)}")
        cpp.append(f"const uint8_t {name}[] = {{\n{c_bytes(data)}\n}};\n")

    h += ["", "    // The tiles, by number: a word a row, the leftmost pixel in the low 4 bits.",
          f"    extern const uint32_t Tiles[{len(TILES)}][8];", f"    extern const uint16_t Tiles_Small[{len(SMALL)}][4];"]
    cpp.append(f"const uint32_t Tiles[{len(TILES)}][8] = {{")
    for i, n in enumerate(TILES):
        cpp.append("    { " + ", ".join(f"0x{w:08x}" for w in tile_words(f"Tile_{n}", 8)) + f" }},    // {i} {n}")
    cpp += ["};", "", f"const uint16_t Tiles_Small[{len(SMALL)}][4] = {{"]
    for i, n in enumerate(SMALL):
        cpp.append("    { " + ", ".join(f"0x{w:04x}" for w in tile_words(f"TileSmall_{n}", 4)) + f" }},    // {i} {n}")
    cpp += ["};", ""]
    total += len(TILES) * 32 + len(SMALL) * 8
    h += ["", "}", ""]
    cpp += ["}", ""]

    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text("\n".join(h))
    (OUT / "Sprites.cpp").write_text("\n".join(cpp))

    # A sheet of every picture, 4x, on grey, to look at.
    x = y = rowh = 0
    W = 260
    place = []
    for name, px in pictures:
        w, hh = len(px[0]), len(px)
        if x + w > W:
            x, y, rowh = 0, y + rowh + 3, 0
        place.append((name, px, x, y))
        x += w + 3
        rowh = max(rowh, hh)
    sheet = Image.new("RGB", (W, y + rowh), (90, 90, 90))
    for name, px, ox, oy in place:
        pal = palette_of(name)
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR:
                    sheet.putpixel((ox + xx, oy + yy), pal[c])
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(ART / SHEET)
    print(f"{len(pictures)} pictures, {total} bytes. Sheet: {(ART / SHEET).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
