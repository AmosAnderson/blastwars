"""Pack the indexed poster and district PNGs into native CGB tiles. Requires Pillow."""
from pathlib import Path
from shutil import copyfile
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ENGINE = ROOT / "plugins/terminal/engine"
SCENES = ["title", "bronx", "brooklyn", "manhattan", "queens", "coney", "park", "subway"]


def array(name, values):
    chunks = [values[n:n + 16] for n in range(0, len(values), 16)]
    rows = ["    " + ", ".join(map(str, chunk)) for chunk in chunks]
    return "static const uint8_t " + name + "[] = {\n" + ",\n".join(rows) + "\n};\n"


def planar(pixels):
    data = []
    for row in range(8):
        for bit in (0, 1):
            data.append(sum(((pixels[row * 8 + x] >> bit) & 1) << (7 - x) for x in range(8)))
    return data


def pack(name):
    im = Image.open(ROOT / "art" / (name + ".png"))
    assert im.mode == "P" and im.size == (160, 144 if name == "title" else 32)
    unique, tiles, attrs, patterns = {}, [], [], []
    count = 0
    for y in range(0, im.height, 8):
        for x in range(0, im.width, 8):
            pixels = [im.getpixel((xx, yy)) for yy in range(y, y+8) for xx in range(x, x+8)]
            families = {p // 4 for p in pixels}
            assert len(families) == 1 and max(families) < 4
            raw = tuple(planar(pixels))
            if raw not in unique:
                patterns.extend(raw)
                for flip_x, flip_y, flags in [(1,1,96),(0,1,64),(1,0,32),(0,0,0)]:
                    transformed = [pixels[(7-yy if flip_y else yy)*8 + (7-xx if flip_x else xx)]
                                   for yy in range(8) for xx in range(8)]
                    unique[tuple(planar(transformed))] = (count, flags)
                count += 1
            tile, flags = unique[raw]
            tiles.append(tile)
            attrs.append(8 | flags | (4 + families.pop()))
    # Bank 1 holds the poster. Bank 0 keeps two skyline slots after the font.
    assert count <= (255 if name == "title" else 78), (name, count)
    return (array("patterns", patterns) + array("map", tiles) + array("attrs", attrs)
            + f"void art_{name}(uint8_t y, uint8_t reload) BANKED {{\n"
            + f"    bw_picture(y, {im.height // 8}, {count}, patterns, map, attrs, reload);\n}}\n")


for scene in SCENES:
    (ENGINE / "src/core" / ("art_" + scene + ".c")).write_text(
        "/* Generated from art/" + scene + ".png by tools/pack_art.py */\n"
        '#pragma bank 255\n#include "blast.h"\n' + pack(scene))

# Keep the editor scene thumbnail synchronized with the cartridge poster.
copyfile(ROOT / "art/title.png", ROOT / "assets/backgrounds/last_express.png")
font = Image.open(ROOT / "assets/fonts/bench-mono.png").convert("RGB")
glyphs = []
for code in range(32, 96):
    index = code - 32
    x, y = index % 16 * 8, index // 16 * 8
    pixels = [3 if font.getpixel((xx, yy))[0] < 96 else 0
              for yy in range(y, y + 8) for xx in range(x, x + 8)]
    glyphs.extend(planar(pixels))

# Tile 96 is a dotted divider, 97 a right-facing selection pointer, 98/99 rails.
for tile in [[0]*24 + [2,2,0,0,2,2,0,0] + [0]*32,
             [3 if 1 <= x <= 1+min(y,6-y) and y < 7 else 0 for y in range(8) for x in range(8)],
             [2 if x == 3 else 0 for y in range(8) for x in range(8)],
             [3 if (x-3)**2+(y-3)**2 <= 8 else 2 if x == 3 else 0 for y in range(8) for x in range(8)]]:
    glyphs.extend(planar(tile))
(ENGINE / "src/core/bw_font.inc").write_text(array("font_tiles", glyphs))
