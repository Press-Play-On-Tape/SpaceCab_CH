"""Reads the Pokitto's bitmaps (original/src/Images/**/*.h): width, height,
then 4 bits a pixel in palettePico, two pixels a byte (the left one in the
high nibble), each row padded to a whole byte. Colour 14 was the Pokitto's
"invisible" colour.

    from pokitto_bitmap import load_all
    images = load_all()          # {name: rows of palettePico indices}
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMAGES = ROOT / "original" / "src" / "Images"

ARRAY = re.compile(r"constexpr\s+uint8_t\s+(\w+)\s*\[\s*\]\s*=\s*\{(.*?)\};", re.S)


def parse(text):
    """Every bitmap in a header: {name: rows of palettePico indices}."""
    out = {}
    for name, body in ARRAY.findall(text):
        body = re.sub(r"//[^\n]*", "", body)
        values = [int(v, 0) for v in re.findall(r"0x[0-9a-fA-F]+|\d+", body)]
        if len(values) < 2:
            continue
        w, h = values[0], values[1]
        stride = (w + 1) // 2
        data = values[2:]
        if len(data) != stride * h:
            continue            # not a bitmap
        out[name] = [[(data[y * stride + x // 2] >> (4 if x % 2 == 0 else 0)) & 15 for x in range(w)]
                     for y in range(h)]
    return out


def load_all(folder=IMAGES):
    images = {}
    for path in sorted(folder.rglob("*.h")):
        images.update(parse(path.read_text(errors="replace")))
    return images
