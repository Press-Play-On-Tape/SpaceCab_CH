#!/usr/bin/env python3
"""Makes the first art/*.png from the Pokitto's images (original/src/Images).

    python3 scripts/convert_pokitto_art.py              every PNG not there yet
    python3 scripts/convert_pokitto_art.py HUD Pause    these, even if they are there
    python3 scripts/convert_pokitto_art.py --force      all of them (your edits are lost)

Pictures are copied pixel for pixel, in the game's palette (make_art.py's
PAL). Only the HUD is changed: the Pokitto's was 110 wide, CHGame's screen is
128, so each of its boxes is stretched. The Splash_*.png are Regicide_CH's and
the Sound_*.png are Kong-II_CH's: they are not made here.
"""
import sys

from PIL import Image

from make_art import ART, CLEAR, PAL
from pokitto_bitmap import load_all

# PNG name: the Pokitto's name.
SAME = {
    "Title_Logo": "SpaceCabLogo", "Title_Scores": "Scores_Flag", "Title_Editor": "Design_Flag",
    "GameOver": "Gameover", "Pause": "Pause", "HighScore": "HighScore", "HighScore_Highlight": "HS_Highlight",
    "Checkers_Large": "Checkers_Large", "Checkers_Small": "Checkers", "Alert": "Alert", "Badge": "EndOfGameBadge",
    "HUD_Fall_1": "Falling_1G", "HUD_Fall_2": "Falling_2G", "HUD_Fall_3": "Falling_3G",
    "Cab_Right": "SpaceTaxi_facingRight", "Cab_Left": "SpaceTaxi_facingLeft",
    "Cab_Gear_Right": "SpaceCabWithRamp_Right", "Cab_Gear_Left": "SpaceCabWithRamp_Left",
    "Thruster_Right_0": "ThrusterRight_Frame0", "Thruster_Right_1": "ThrusterRight_Frame1",
    "Thruster_Left_0": "ThrusterLeft_Frame0", "Thruster_Left_1": "ThrusterLeft_Frame1",
    "Customer_Flat": "Customer_Flat", "Customer_Wave_0": "Customer_Frame1", "Customer_Wave_1": "Customer_Frame2",
    "Customer_Left_0": "Customer_Run_Left", "Customer_Left_1": "Customer_Run_Left_2",
    "Customer_Right_0": "Customer_Run_Right", "Customer_Right_1": "Customer_Run_Right_2",
    "Hail_GoTo": "Hail", "Hail_ToGate": "Hail_GoGate", "Hail_Ouch": "Hail_Ouch",
    "Editor_Cursor": "Cursor", "Editor_Panel": "Panel", "Editor_UpDown": "UpDown",
    "Editor_UpDown_On": "UpDown_Highlight", "Editor_Cab": "SpaceCab_Sml", "Editor_Cab_Grey": "SpaceCab_Sml_Grey",
}
SAME.update({f"Explode_{i}_{s}": f"SpaceTaxi_OutOfFuel_{i}{s[0]}" for i in range(1, 5) for s in ("Right", "Left")})
SAME.update({f"Arrow_{d}": f"Arrow{d}" for d in ("U", "UR", "R", "DR", "D", "DL", "L", "UL")})
SAME.update({f"Dollars_{i}": f"Dollars_0{i}" for i in range(1, 6)})
SAME.update({f"Hail_Number_{i}": f"Number{i}" for i in range(1, 10)})

# The level's tiles, 8 x 8, and the editor's, 4 x 4.
TILES = {"Empty": "Empty", "Platform": "Plat1", "Edge": "Edge1", "Water": "Water", "Sign": "Sign1", "Gate": "Gate1",
         "Metal": "Metal", "Shade": "Meta2", "Rocks": "Rocks", "Bricks": "Brick", "Grass": "Grass", "Sand": "Sand1",
         "SpikeUp": "SpikesUp", "SpikeDown": "SpikesDown", "Lever": "Leve1", "GateUpright": "Gate2",
         "LeverPulled": "Leve2"}
SAME.update({f"Tile_{k}": v for k, v in TILES.items()})
SAME.update({f"TileSmall_{k}": f"{v}_Sml" for k, v in TILES.items()})
SAME["TileSmall_Fuel"] = "Fuel1_Sml"
SAME["Tile_Water_Alt"] = "WaterAlt"
SAME.update({f"Tile_Fuel_{i}": f"Fuel_{i}" for i in range(1, 5)})
SAME.update({f"Tile_Stars_{i}": f"Empty_Stars{i}" for i in range(1, 5)})


def to_ch(rows):
    """The Pokitto's 14 (clear) is 15 here, and its 15 (peach) is 14."""
    return [[{14: CLEAR, 15: 14}.get(c, c) for c in row] for row in rows]


def hud(images):
    """The 110-wide HUD, 128 wide: its boxes' empty columns (just after each
    icon) are repeated: 5 in the score's, 5 the fuel's, 4 the cabs', 4 the fare's."""
    out = []
    for row in to_ch(images["FULL_HUD"]):
        for col, n in ((94, 4), (74, 4), (43, 5), (12, 5)):
            row = row[:col] + [row[col]] * n + row[col:]
        out.append(row)
    return out


def save(name, rows):
    im = Image.new("P", (len(rows[0]), len(rows)))
    im.putpalette([v for c in PAL for v in c])
    im.putdata([c for row in rows for c in row])
    im.save(ART / f"{name}.png", transparency=CLEAR)


def main():
    force = "--force" in sys.argv
    names = [a for a in sys.argv[1:] if not a.startswith("-")]
    images = load_all()
    made = {n: to_ch(images[p]) for n, p in SAME.items()}
    made["HUD"] = hud(images)
    unknown = [n for n in names if n not in made]
    if unknown:
        sys.exit("not one of the Pokitto's: " + ", ".join(unknown))
    ART.mkdir(exist_ok=True)
    n = 0
    for name, rows in made.items():
        if names and name not in names:
            continue
        if (ART / f"{name}.png").exists() and not force and not names:
            continue
        save(name, rows)
        n += 1
    print(f"{n} PNGs written to art/")


if __name__ == "__main__":
    main()
