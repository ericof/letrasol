"""Build everything in msx1/gen/, the files on the MSX1 version's disk, from
tools/art_msx1.py and data/.

    python tools/build_msx1.py            write msx1/gen/
    python tools/build_msx1.py --check    fail if msx1/gen/ is out of date

TITLE.PAT, TITLE.COL    the title: patterns and colours, in video memory's order
GAME.PAT, GAME.COL      the screen of a round, with an empty board
GAME.DAY                what a change of light does to each strip of that screen
NIGHT.TAB               from a day colour to its night colour: sky, then sea
WORDS.EN, .PT, .ES      the words (see pack_words)

Standard library only.
"""

from itertools import groupby
from pathlib import Path

import sys


sys.path.insert(0, str(Path(__file__).resolve().parent))

import art
import art_msx1 as a
import build_assets
import words


ROOT = Path(__file__).resolve().parent.parent
WORDS_MAGIC = b"L1"
REFUSE_UNKNOWN = 1
WORDS_LIMIT = 22 * 1024  # what the memory budget leaves for one language
LETTERS = len(words.ALPHABET)
PAIRS = LETTERS**2  # the first two letters of a word
ENDINGS = LETTERS**3  # the last three
ONE_BYTE = 0x80  # differences below this take one byte

# The scenery at night. The far hills share magenta with the sky, and a strip's
# colour is all the MSX has to go by, so both turn the same blue.
SKY_NIGHT = {
    a.BLACK: a.BLACK,
    a.BLUE: a.BLACK,
    a.MAGENTA: a.BLUE,
    a.DRED: a.BLUE,
    a.RED: a.BLUE,
    a.LRED: a.LBLUE,
    a.DYELLOW: a.LBLUE,
}
SEA_NIGHT = {a.MAGENTA: a.BLUE, a.BLUE: a.BLACK, a.BLACK: a.BLACK}
STARS, REFLECTION, SUN, FAR_HILLS = 1, 2, 3, 4  # layers of art_msx1.scenery
FAR_HILLS_NIGHT = a.BLUE


def night(colour, layer, y):
    """The night colour of a scenery pixel, from its colour and its layer."""
    if layer == a.HILLS:
        return a.BLACK
    if layer == FAR_HILLS:
        return FAR_HILLS_NIGHT
    if layer == SUN:
        return a.WHITE  # it becomes the moon
    if y < a.HORIZON:
        return colour if layer == STARS else SKY_NIGHT[colour]
    return {STARS: a.LBLUE, REFLECTION: a.GREY}.get(layer) or SEA_NIGHT[colour]


def cell(x, y):
    """(strip, line) inside a tile of the board, or None outside the tiles."""
    i, j = x - a.BX, y - a.BY
    if 0 <= i < 5 * 24 and 0 <= j < 6 * 22 and j % 22 < 20:
        return i // 8 % 3, j % 22
    return None


def cell_strip(x, y):
    """A strip of an empty tile: pattern, colours, day code, night code.

    A pattern bit is 1 for the letter or the sky and 0 for the tile, so a tile
    changes colour by writing the low half of the byte.
    """
    column, line = cell(x, y)
    edge = line in (0, 19)
    pattern = (0x80 if edge else 0, 0, 0x07 if edge else 0x03)[column]
    if not pattern:
        return 0, a.WHITE << 4 | a.BLACK, 0, 0
    at = x if column == 0 else x + 7
    sky = a.col[y][at]
    dark = night(sky, a.pri[y][at], y)
    return pattern, sky << 4 | a.BLACK, sky << 4, dark << 4


def strip(x, y):
    """The 8 pixels from x: pattern, colours, day code, night code.

    The day code says what nightfall does to the strip while a round is on:

        0x00   interface: leave it alone
        0xN0   a tile's edge: change the sky, in the high half, and nothing else
        other  scenery: replace the byte

    The night code is the byte to write, in the same form.
    """
    if cell(x, y):
        return cell_strip(x, y)
    pattern, day, front = plain_strip(x, y)
    paper = day & 0x0F
    dark = night(paper, front[paper], y) if front[paper] < a.UI else None
    if min(front.values()) >= a.UI:
        return pattern, day, 0, 0
    if front[day >> 4] >= a.UI:
        if dark == paper:  # text on the black band at the top
            return pattern, day, 0, 0
        sys.exit(f"Interface and scenery share a strip at {x},{y}")
    return pattern, day, day, night(day >> 4, front[day >> 4], y) << 4 | dark


def plain_strip(x, y):
    """Pattern, colours, and the front layer of each colour, for any picture."""
    pixels = a.col[y][x : x + 8]
    front = {}
    for colour, layer in zip(pixels, a.pri[y][x : x + 8], strict=True):
        front[colour] = max(layer, front.get(colour, 0))
    if len(front) > 2:
        sys.exit(f"Three colours in the strip at {x},{y}")
    paper, *rest = sorted(front, key=lambda c: (front[c], c))
    ink = rest[0] if rest else paper
    pattern = sum(0x80 >> i for i, c in enumerate(pixels) if c == ink and ink != paper)
    return pattern, ink << 4 | paper, front


def positions():
    """Every strip, in video memory's order: characters, then their 8 lines."""
    for row in range(a.H // 8):
        for column in range(a.W // 8):
            for line in range(8):
                yield column * 8, row * 8 + line


def title_files():
    a.title()
    a.resolve()
    strips = [plain_strip(x, y) for x, y in positions()]
    return {
        "TITLE.PAT": bytes(pattern for pattern, _, _ in strips),
        "TITLE.COL": bytes(colours for _, colours, _ in strips),
    }


def draw_game():
    """The screen of a round before the game writes on it."""
    a.scenery()
    a.board("", [])
    a.keyboard({}, art.LANGS["EN"]["rows"])
    a.header("", "")
    a.resolve()


def night_tables(strips):
    """Two tables of 256 bytes, for the sky and for the sea, from the pairs of day
    and night codes. The MSX looks a strip up by its line and its day code only.
    """
    tables = [bytearray(256), bytearray(256)]
    seen = {}
    clashes = 0
    for (_, y), (_, _, day, dark) in strips:
        place = int(y >= a.HORIZON), day
        clashes += seen.setdefault(place, dark) != dark
        tables[place[0]][day] = dark
    if clashes:
        sys.exit(f"msx1: {clashes} strips have a day colour with two night colours.")
    return bytes(tables[0] + tables[1])


def game_files():
    draw_game()
    strips = [((x, y), strip(x, y)) for x, y in positions()]
    return {
        "GAME.PAT": bytes(s[0] for _, s in strips),
        "GAME.COL": bytes(s[1] for _, s in strips),
        "GAME.DAY": bytes(s[2] for _, s in strips),
        "NIGHT.TAB": night_tables(strips),
    }


def difference(value):
    if value < ONE_BYTE:
        return bytes([value])
    return bytes([ONE_BYTE | value >> 8, value & 0xFF])


def pack_words(folder):
    """The words of one language, as the MSX1 version reads them.

        2 bytes      "L1"
        1 byte       flags: bit 0 = refuse unknown words
        2 + 2        number of words, number of answers
        730 x 2      where the words of each first pair of letters start, counted
                     from the first word; then where the last pair's words end
        the words    in order: the last three letters as a number, less the one
                     before in the same pair. One byte below 128, or else two:
                     0x80 | high, low
        1 bit each   can the word be an answer? The first word is in bit 0

    Numbers of two bytes have the low byte first, except in the words.
    Without accepted.txt there are only answers, and the game takes any guess.
    """
    answers = set(words.read(folder / "answers.txt"))
    if not answers:
        sys.exit(f"{folder}/answers.txt has no words.")
    extra = folder / "accepted.txt"
    accepted = extra.exists()
    every = sorted(answers.union(words.read(extra) if accepted else ()), key=words.code)
    pairs = {
        pair: [words.code(w) % ENDINGS for w in group]
        for pair, group in groupby(every, lambda w: words.code(w) // ENDINGS)
    }
    index, packed = [], b""
    for pair in range(PAIRS):
        index.append(len(packed))
        previous = 0
        for ending in pairs.get(pair, ()):
            packed += difference(ending - previous)
            previous = ending
    index.append(len(packed))
    flags = bytearray(-(-len(every) // 8))
    for n, word in enumerate(every):
        flags[n // 8] |= (word in answers) << n % 8
    data = (
        WORDS_MAGIC
        + bytes([REFUSE_UNKNOWN if accepted else 0])
        + b"".join(n.to_bytes(2, "little") for n in (len(every), len(answers), *index))
        + packed
        + flags
    )
    if len(data) > WORDS_LIMIT:
        over = len(data) - WORDS_LIMIT
        remove = -(-over * len(every) // (len(packed) + len(flags)))
        sys.exit(
            f"{folder}: the words take {len(data)} bytes, and MSX1 has room for "
            f"{WORDS_LIMIT}. Remove about {remove} words."
        )
    return data


def build():
    files = title_files() | game_files()
    for lang in build_assets.LANGS:
        files[f"WORDS.{lang.upper()}"] = pack_words(ROOT / "data/words" / lang)
    return files


def main():
    build_assets.update(ROOT / "msx1/gen", build(), "--check" in sys.argv[1:])


if __name__ == "__main__":
    main()
