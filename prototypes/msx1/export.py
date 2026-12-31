"""Turn the MSX1 artwork into C tables for the effects test: gen/scene.h.

Every 8x1 strip becomes a pattern byte and two colour bytes, day and night. The
colour bytes also say how nightfall must treat the strip while a game is on:

    0x00   interface: leave it alone
    0xN0   a tile's edge: the sky (high nibble) changes, the tile does not
    other  scenery: replace the byte
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "tools"))

import art
import art_msx1 as a

SKY_NIGHT = {a.BLACK: a.BLACK, a.BLUE: a.BLACK, a.MAGENTA: a.BLUE, a.DRED: a.BLUE,
             a.RED: a.BLUE, a.LRED: a.LBLUE, a.DYELLOW: a.LBLUE}
SEA_NIGHT = {a.MAGENTA: a.BLUE, a.BLUE: a.BLACK, a.BLACK: a.BLACK}


def night(c, p, y):
    """The night colour of a scenery pixel, from its colour and layer."""
    if p in (4, a.HILLS):
        return a.BLACK
    if p == 3:
        return a.WHITE  # the sun becomes the moon
    if y < a.HORIZON:
        return c if p == 1 else SKY_NIGHT[c]
    return {1: a.LBLUE, 2: a.GREY}.get(p) or SEA_NIGHT[c]


def cell_strip(x, y):
    """(column of the tile, line) if this strip belongs to a board tile."""
    i, j = x - a.BX, y - a.BY
    if 0 <= i < 120 and 0 <= j < 132 and j % 22 < 20:
        return i // 8 % 3, j % 22
    return None


def strip(x, y):
    colours, layers = a.col[y][x:x + 8], a.pri[y][x:x + 8]
    layer = {c: max(p for c2, p in zip(colours, layers) if c2 == c) for c in set(colours)}
    cell = cell_strip(x, y)
    if cell:
        # Pattern bit 1 = letter or sky, 0 = tile. Changing the tile's colour is
        # then a matter of writing the low nibble.
        column, line = cell
        edge = line in (0, 19)
        pattern = {0: 0x80 if edge else 0, 1: 0, 2: 0x07 if edge else 0x03}[column]
        if not pattern:
            return 0, a.WHITE << 4 | a.BLACK, 0, 0
        i = 0 if column == 0 else 7
        sky = colours[i]
        dark = night(sky, layers[i], y)
        return pattern, sky << 4 | a.BLACK, sky << 4, dark << 4
    front = sorted(layer, key=lambda c: layer[c])
    ink = front[-1]
    paper = front[0]
    pattern = sum(0x80 >> i for i, c in enumerate(colours) if c == ink) if ink != paper else 0
    day = ink << 4 | paper
    if min(layer.values()) >= a.UI:
        return pattern, day, 0, 0
    if layer[ink] >= a.UI:
        if night(paper, layer[paper], y) == paper:  # text on the black band at the top
            return pattern, day, 0, 0
        sys.exit(f"Interface and scenery share a strip at {x},{y}")
    return pattern, day, day, night(ink, layer[ink], y) << 4 | night(paper, layer[paper], y)


def array(name, data):
    lines = [", ".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32)]
    return f"const u8 {name}[] =\n{{\n\t" + ",\n\t".join(lines) + "\n};\n\n"


def sprite(rows):
    """16x16 pattern in the VDP's order: left half, then right half."""
    out = []
    for half in (0, 8):
        out += [sum(0x80 >> i for i in range(8) if rows[j][half + i]) for j in range(16)]
    return out


def picture(points):
    g = [[0] * 16 for _ in range(16)]
    for x, y, w, h in points:
        for j in range(h):
            for i in range(w):
                g[y + j][x + i] = 1
    return g


# Top two lines, middle, last three, then the letter. In the order of the C enum.
SHADES = ((a.BLACK, a.BLACK, a.BLACK, a.WHITE), (a.WHITE, a.GREY, a.GREY, a.BLACK),
          (a.LYELLOW, a.DYELLOW, a.DYELLOW, a.BLACK), (a.LGREEN, a.GREEN, a.DGREEN, a.BLACK))
HEIGHTS = (20, 14, 8, 2)


def squash_tables():
    """What each of a tile's 20 lines shows at each height of a flip.

    Working this out on the Z80 took 2.2 frames per tile. Looking it up is fast.
    """
    sources, colours = [], []
    for height in HEIGHTS:
        top = (20 - height) // 2
        inside = [(line - top) * 20 // height if 0 <= line - top < height else None for line in range(20)]
        sources += [0 if i is None else i for i in inside]  # line 0 of a letter is blank
    for upper, body, foot, ink in SHADES:
        for height in HEIGHTS:
            top = (20 - height) // 2
            for line in range(20):
                i = (line - top) * 20 // height if 0 <= line - top < height else None
                fill = a.BLACK if i is None else upper if i < 2 else foot if i >= 17 else body
                colours.append(ink << 4 | fill)
    return ("// Line of the letter shown on each line: [height][20].\n" + array("g_SquashLine", sources)
            + "// Colour of each line: [kind][height][20].\n" + array("g_SquashColour", colours))


def main():
    a.scenery()
    a.board("PRAIA", [])
    a.keyboard({}, art.LANGS["PT"]["rows"])
    a.header("PT", "1/6")
    a.resolve()

    tables = [[], [], [], []]
    # VRAM order: 24 rows of 32 characters, 8 lines each.
    for row in range(24):
        for column in range(32):
            for line in range(8):
                for table, value in zip(tables, strip(column * 8, row * 8 + line)):
                    table.append(value)

    used = sorted(set("LIVROCARTAGRAMAPRATO"))
    letters = []
    for ch in used:
        for column in (0, 1):  # the letter sits 6 pixels into the tile, 3 lines down
            rows = [0] * 3
            for row in art.big(ch):
                line = [0] * 6 + row
                rows.append(sum(0x80 >> i for i in range(8) if line[column * 8 + i]))
            letters += rows + [0] * 3

    moon = picture([(1, 1, 6, 4), (10, 9, 4, 3), (3, 12, 6, 3)])
    stars = picture([(2, 3, 1, 1), (11, 1, 1, 1), (7, 11, 1, 1)])
    cursor = picture([(6, 14, 10, 2)])

    text = "// GENERATED by export.py. Do not edit.\n#pragma once\n\n"
    text += array("g_Pattern", tables[0]) + array("g_Colour", tables[1])
    text += array("g_Day", tables[2]) + array("g_Night", tables[3])
    text += "// Two columns of 20 lines for each letter.\n" + array("g_Letters", letters)
    text += array("g_Sprites", sprite(moon) + sprite(stars) + sprite(cursor))
    text += squash_tables()
    for i, ch in enumerate(used):
        text += f"#define G_{ch} {i}\n"
    (HERE / "gen").mkdir(exist_ok=True)
    (HERE / "gen" / "scene.h").write_text(text, encoding="utf-8")
    print(f"gen/scene.h: {sum(map(len, tables))} bytes of screen, {len(letters)} of letters")


if __name__ == "__main__":
    main()
