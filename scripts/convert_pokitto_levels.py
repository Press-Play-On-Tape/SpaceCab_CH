#!/usr/bin/env python3
"""Makes the first levels/*.txt from the Pokitto's SD card files
(original/music/SPCAB_FILES/SPCAB000.raw ... 012.raw).

    python3 scripts/convert_pokitto_levels.py [--force]     (--force overwrites your edits)

The title's level (00) gets five more rows of sky: it was 88 pixels tall, the
Pokitto's screen, and is 128 here. The rest are as they were.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "original" / "music" / "SPCAB_FILES"
OUT = ROOT / "levels"

#        0 .. 15, the tile numbers in src/utils/Constants.h
CHARS = ".P=~!GMSRB,FD^v/"
TITLE_ROWS = 5


def main():
    OUT.mkdir(exist_ok=True)
    for n in range(13):
        d = (SRC / f"SPCAB{n:03d}.raw").read_bytes()
        name = "Title" if n == 0 else d[:32].decode("latin-1").rstrip(" \0")
        w, h = d[32], d[33]
        size = w * h // 2
        tiles = [t for b in d[34:34 + size] for t in (b >> 4, b & 15)]
        p = 34 + size
        starts = d[p + 1:p + 1 + d[p]]
        p += 1 + d[p]
        ends = d[p + 1:p + 1 + d[p]]
        p += 1 + d[p]
        ox, oy, px, py = (int.from_bytes(d[p + i:p + i + 2], "little", signed=True) for i in (0, 2, 4, 6))
        fuel, fares, _, stops, _, _, gate = d[p + 8:p + 15]
        rows = ["".join(CHARS[t] for t in tiles[y * w:y * w + w]) for y in range(h)]

        signs = [(x, y) for y in range(h) for x in range(w) if tiles[y * w + x] == 4]
        assert signs == [tuple(ends[i * 2:i * 2 + 2]) for i in range(stops)], (n, signs)
        sides = ""
        for i, (x, y) in enumerate(signs):
            assert starts[i * 2 + 1] == y and abs(starts[i * 2] - x) == 1, (n, i)
            sides += "R" if starts[i * 2] > x else "L"

        cabx, caby = px - ox, py - oy
        if n == 0:
            rows[1:1] = ["." * w] * TITLE_ROWS
            caby += TITLE_ROWS * 8

        slug = re.sub(r"[^A-Za-z0-9]+", "_", name).strip("_")
        path = OUT / f"{n:02d}_{slug}.txt"
        if path.exists() and "--force" not in sys.argv:
            continue
        path.write_text(f"name: {name}\ncab: {cabx}, {caby}\nfuel: {fuel * 10}\nfares: {fares}\n"
                        f"gate: {gate * 10}\ncustomers: {sides}\n\n" + "\n".join(rows) + "\n")
        print(path.relative_to(ROOT))


if __name__ == "__main__":
    main()
