"""Every pixel of LETRASOL, drawn in code.

256x212, 16 colours out of the V9938's 512. The module keeps one global canvas,
`px`, of palette indexes. `build_assets.py` turns it into ROM data; running this
file directly redraws the mock-ups in docs/design (that part needs Pillow).
"""

from pathlib import Path

import math
import random
import sys
import tomllib


W, H = 256, 212
# (R, G, B), 0-7 per channel, as in COLOR=(n,r,g,b)
PAL = [
    (0, 0, 0),  # 0 transparent in TIMP copies
    (1, 1, 2),  # 1 panel / empty tile
    (3, 3, 4),  # 2 absent
    (1, 4, 2),  # 3 right place
    (6, 4, 0),  # 4 wrong place
    (7, 7, 7),  # 5 text
    (1, 0, 3),  # 6 sky: indigo
    (2, 1, 4),  # 7
    (4, 1, 4),  # 8
    (6, 2, 4),  # 9
    (7, 4, 3),  # 10
    (7, 6, 4),  # 11 sun
    (3, 1, 3),  # 12 far mountains
    (1, 0, 2),  # 13 near mountains
    (2, 2, 5),  # 14 sea highlight
    (0, 0, 1),  # 15 silhouettes, shadows
]
PANEL, GREY, GREEN, YELLOW, WHITE, DARK = 1, 2, 3, 4, 5, 15
SKY = [6, 7, 8, 9, 10, 11]
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
FONT = {
    k: v.split()
    for k, v in {
        "A": "01110 10001 10001 11111 10001 10001 10001",
        "B": "11110 10001 10001 11110 10001 10001 11110",
        "C": "01110 10001 10000 10000 10000 10001 01110",
        "D": "11110 10001 10001 10001 10001 10001 11110",
        "E": "11111 10000 10000 11110 10000 10000 11111",
        "F": "11111 10000 10000 11110 10000 10000 10000",
        "G": "01110 10001 10000 10111 10001 10001 01110",
        "H": "10001 10001 10001 11111 10001 10001 10001",
        "I": "01110 00100 00100 00100 00100 00100 01110",
        "J": "00111 00010 00010 00010 00010 10010 01100",
        "K": "10001 10010 10100 11000 10100 10010 10001",
        "L": "10000 10000 10000 10000 10000 10000 11111",
        "M": "10001 11011 10101 10101 10001 10001 10001",
        "N": "10001 11001 10101 10011 10001 10001 10001",
        "O": "01110 10001 10001 10001 10001 10001 01110",
        "P": "11110 10001 10001 11110 10000 10000 10000",
        "Q": "01110 10001 10001 10001 10101 10010 01101",
        "R": "11110 10001 10001 11110 10100 10010 10001",
        "S": "01111 10000 10000 01110 00001 00001 11110",
        "T": "11111 00100 00100 00100 00100 00100 00100",
        "U": "10001 10001 10001 10001 10001 10001 01110",
        "V": "10001 10001 10001 10001 10001 01010 00100",
        "W": "10001 10001 10001 10101 10101 11011 10001",
        "X": "10001 10001 01010 00100 01010 10001 10001",
        "Y": "10001 10001 01010 00100 00100 00100 00100",
        "Z": "11111 00001 00010 00100 01000 10000 11111",
        "0": "01110 10001 10011 10101 11001 10001 01110",
        "1": "00100 01100 00100 00100 00100 00100 01110",
        "2": "01110 10001 00001 00110 01000 10000 11111",
        "3": "11110 00001 00001 01110 00001 00001 11110",
        "5": "11111 10000 11110 00001 00001 10001 01110",
        "7": "11111 00001 00010 00100 01000 01000 01000",
        "8": "01110 10001 10001 01110 10001 10001 01110",
        "9": "01110 10001 10001 01111 00001 00001 01110",
        "?": "01110 10001 00001 00110 00100 00000 00100",
        "-": "00000 00000 00000 11111 00000 00000 00000",
        ".": "00000 00000 00000 00000 00000 00000 00100",
        "!": "00100 00100 00100 00100 00100 00000 00100",
        "¡": "00100 00000 00100 00100 00100 00100 00100",
        ":": "00000 00100 00000 00000 00000 00100 00000",
        "4": "00010 00110 01010 10010 11111 00010 00010",
        "6": "01110 10000 10000 11110 10001 10001 01110",
        "/": "00001 00001 00010 00100 01000 10000 10000",
        ",": "00000 00000 00000 00000 00000 00000 00100 01000",
        "♪": "00110 00101 00100 00100 01100 11100 01000",
    }.items()
}

# accented letter -> base glyph plus two rows drawn above it
ACCENTS = {
    "Á": ("A", "00010 00100"),
    "É": ("E", "00010 00100"),
    "Í": ("I", "00010 00100"),
    "Ó": ("O", "00010 00100"),
    "Ú": ("U", "00010 00100"),
    "Â": ("A", "00100 01010"),
    "Ê": ("E", "00100 01010"),
    "Ô": ("O", "00100 01010"),
    "Ã": ("A", "01101 10110"),
    "Õ": ("O", "01101 10110"),
    "Ñ": ("N", "01101 10110"),
}

# Palette entries that change at night. The rest stay, so the board stays readable.
NIGHT = {
    6: (0, 0, 1),
    7: (0, 0, 2),
    8: (0, 1, 3),
    9: (1, 1, 3),
    10: (2, 2, 4),
    11: (6, 6, 6),
    12: (1, 0, 2),
    13: (0, 0, 1),
    14: (1, 2, 4),
    15: (0, 0, 0),
}

# Text and sample rounds. "win" ends in the answer; "lose" is (guesses, answer).
LANGS = {
    "EN": {
        "menu": 0,
        "rows": ("QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"),
        "win": ["STONE", "LEARN", "PEACE", "BEACH"],
        "lose": (["GHOST", "LIGHT", "RIGHT", "MIGHT", "FIGHT", "TIGHT"], "NIGHT"),
        "won": "WELL DONE!",
        "stats": "WINS 12   STREAK 5",
        "lost": "CLOSE!",
        "answer": "THE WORD WAS",
        "again": "ENTER: NEW WORD",
    },
    "PT": {
        "menu": 1,
        "rows": ("QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"),
        "win": ["LIVRO", "CARTA", "GRAMA", "PRAIA"],
        "lose": (["MOLHO", "PALHA", "CALHA", "TALHA", "GALHA", "VALHA"], "FALHA"),
        "won": "MUITO BEM!",
        "stats": "VITÓRIAS 12   SEQUÊNCIA 5",
        "lost": "QUASE!",
        "answer": "A PALAVRA ERA",
        "again": "ENTER: NOVA PALAVRA",
    },
    "ES": {
        "menu": 2,
        "rows": ("QWERTYUIOP", "ASDFGHJKLÑ", "ZXCVBNM"),
        "win": ["SALTO", "CLARA", "PLAZA", "PLAYA"],
        "lose": (["SILLA", "CALLA", "MALLA", "TALLA", "VALLA", "HALLA"], "FALLA"),
        "won": "¡MUY BIEN!",
        "stats": "VICTORIAS 12   RACHA 5",
        "lost": "¡CASI!",
        "answer": "LA PALABRA:",
        "again": "ENTER: NUEVA PALABRA",
    },
}

px = [[0] * W for _ in range(H)]


def put(x, y, c):
    if 0 <= x < W and 0 <= y < H:
        px[y][x] = c


def rect(x, y, w, h, c):
    for j in range(y, y + h):
        for i in range(x, x + w):
            put(i, j, c)


def box(x, y, w, h, fill, edge=None):
    """Filled box with the four corner pixels left showing the backdrop."""
    corners = {(x, y), (x + w - 1, y), (x, y + h - 1), (x + w - 1, y + h - 1)}
    for j in range(y, y + h):
        for i in range(x, x + w):
            if (i, j) in corners:
                continue
            on_edge = i in (x, x + w - 1) or j in (y, y + h - 1)
            put(i, j, edge if on_edge and edge is not None else fill)


def big(ch):
    """Double a 5x7 glyph to 10x14 with Scale2x, which rounds the diagonals."""
    g = [[int(c) for c in r] for r in FONT[ch]]
    at = lambda i, j: g[j][i] if 0 <= i < 5 and 0 <= j < 7 else 0
    out = [[0] * 10 for _ in range(14)]
    for j in range(7):
        for i in range(5):
            p, a, b, c, d = (
                at(i, j),
                at(i, j - 1),
                at(i + 1, j),
                at(i - 1, j),
                at(i, j + 1),
            )
            out[2 * j][2 * i] = a if c == a and c != d and a != b else p
            out[2 * j][2 * i + 1] = b if a == b and a != c and b != d else p
            out[2 * j + 1][2 * i] = c if d == c and d != b and c != a else p
            out[2 * j + 1][2 * i + 1] = d if b == d and b != a and d != c else p
    return out


def small(ch):
    return [[int(c) for c in r] for r in FONT[ch]]


def glyph(x, y, bits, c):
    for j, row in enumerate(bits):
        for i, b in enumerate(row):
            if b:
                put(x + i, y + j, c)


def text(x, y, s, c, maker=small, step=6):
    for n, ch in enumerate(s):
        if ch in ACCENTS:
            ch, marks = ACCENTS[ch]
            glyph(x + n * step, y - 3, [[int(b) for b in r] for r in marks.split()], c)
        if ch != " ":
            glyph(x + n * step, y, maker(ch), c)


def centred(y, s, c, maker=small, step=6, width=5):
    text((W - (len(s) - 1) * step - width) // 2, y, s, c, maker, step)


HORIZON = 128
SUN_X, SUN_Y, SUN_R = 212, 108, 25


def sky(rng):
    for y in range(HORIZON):
        t = (y / (HORIZON - 1)) ** 0.9 * (len(SKY) - 1)
        lo = min(int(t), len(SKY) - 2)
        for x in range(W):
            put(x, y, SKY[lo + (t - lo > (BAYER[y % 4][x % 4] + 0.5) / 16)])
    for _ in range(46):
        put(rng.randrange(W), int(rng.random() ** 1.6 * 56), WHITE)


def sun():
    """Half set, with cut-out bands."""
    cx, cy, r = SUN_X, SUN_Y, SUN_R
    for y in range(cy - r, HORIZON):
        for x in range(cx - r, cx + r + 1):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                put(x, y, 10 if y > cy - 6 and (y - cy) % 6 == 0 else 11)


def sea(rng):
    """Dithered depth, then the sun's reflection."""
    for y in range(HORIZON, H):
        t = (y - HORIZON) / (H - HORIZON)
        for x in range(W):
            put(x, y, 6 if t * 1.3 > (BAYER[y % 4][x % 4] + 0.5) / 16 else 7)
    for y in range(HORIZON + 2, H, 3):
        for _ in range(9):
            x0 = rng.randrange(W)
            rect(x0, y, rng.randrange(3, 10), 1, 14)
        half = 22 - (y - HORIZON) // 6
        x0 = SUN_X - half + rng.randrange(-3, 4)
        rect(x0, y, 2 * half, 1, 11 if y < HORIZON + 24 else 10)


def mountains():
    for x in range(W):
        far = 104 - 13 * math.sin(x / 27 + 0.6) - 6 * math.sin(x / 11)
        rect(
            x,
            int(far) if x < 176 else int(far + (x - 176) * 0.7),
            1,
            max(0, HORIZON - int(far if x < 176 else far + (x - 176) * 0.7)),
            12,
        )
        near = 88 + 40 * ((x - 30) / 62) ** 2 + 2 * math.sin(x / 3)
        rect(x, int(near), 1, max(0, HORIZON - int(near)), 13)


def palms():
    for bx, by, top, lean in ((14, 212, 84, 14), (246, 212, 72, -12)):
        for y in range(top, by):
            u = (by - y) / (by - top)
            rect(int(bx + lean * u * u), y, 4 if u < 0.5 else 3, 1, DARK)
        hx = bx + lean + 1
        for ang in (-2.95, -2.35, -1.75, -1.15, -0.55, 0.05):
            for s in range(0, 68):
                d = s / 2
                x = hx + math.cos(ang) * d
                y = top + math.sin(ang) * d * 0.75 + d * d / 52
                put(int(x), int(y), DARK)
                if s > 6:
                    for k in range(int(7 * math.sin(math.pi * d / 36)) + 1):
                        if int(x) % 2 == 0 or k < 2:
                            put(int(x), int(y) + k, DARK)


def background():
    """The scenery, back to front. The fixed seed makes every build the same."""
    rng = random.Random(7)
    sky(rng)
    sun()
    sea(rng)
    mountains()
    palms()


def score(guess, answer):
    """Two passes: greens first, then yellows from the letters left over."""
    res, left = [GREY] * 5, list(answer)
    for i in range(5):
        if guess[i] == answer[i]:
            res[i] = GREEN
            left.remove(guess[i])
    for i in range(5):
        if res[i] == GREY and guess[i] in left:
            res[i] = YELLOW
            left.remove(guess[i])
    return res


GX, GY, TILE, PITCH = 74, 24, 20, 22
KX, KY, KW, KH = 28, 162, 18, 14


def tile(x, y, ch, fill, edge=None):
    box(x, y, TILE, TILE, fill, edge)
    if ch:
        glyph(x + 6, y + 4, big(ch), DARK)
        glyph(x + 5, y + 3, big(ch), WHITE)


def board(answer, guesses, typing=None):
    keys = {}
    rank = {GREY: 0, YELLOW: 1, GREEN: 2}
    for row in range(6):
        y = GY + row * PITCH
        if row < len(guesses):
            word = guesses[row]
            for i, c in enumerate(score(word, answer)):
                tile(GX + i * PITCH, y, word[i], c)
                if word[i] not in keys or rank[c] > rank[keys[word[i]]]:
                    keys[word[i]] = c
            continue
        word = typing if typing and row == len(guesses) else ""
        for i in range(5):
            ch = word[i : i + 1]
            tile(GX + i * PITCH, y, ch, PANEL, WHITE if ch else GREY)
        if word and len(word) < 5:
            rect(GX + len(word) * PITCH + 5, y + 15, 10, 2, WHITE)
    return keys


def keyboard(keys, rows):
    def key(x, y, w, label):
        absent = keys.get(label) == GREY
        fill = PANEL if absent else keys.get(label, WHITE)
        ink = GREY if absent else DARK if fill == WHITE else WHITE
        box(x, y, w, KH, fill)
        text(x + (w - 6 * len(label) + 1) // 2, y + 4, label, ink)

    for r, letters in enumerate(rows[:2]):
        for i, ch in enumerate(letters):
            key(KX + 10 * (10 - len(letters)) + i * 20, KY + r * 16, KW, ch)
    y = KY + 32
    key(KX, y, 28, "OK")
    for i, ch in enumerate(rows[2]):
        key(KX + 30 + i * 20, y, KW, ch)
    key(KX + 170, y, 28, "DEL")


def header(lang="", count="", fill=PANEL):
    text(82, 5, "LETRASOL", DARK, big, 12)
    text(81, 4, "LETRASOL", WHITE, big, 12)
    box(8, 4, 20, 13, PANEL, GREY)
    text(13, 7, lang, WHITE)
    box(222, 4, 26, 13, fill, GREY if fill == PANEL else WHITE)
    text(227, 7, count, WHITE)


def huge(ch):
    """Every pixel of the 10x14 glyph doubled: 20x28."""
    return [[b for b in row for _ in (0, 1)] for row in big(ch) for _ in (0, 1)]


# The title's two rows of tiles. SOL is the colour of the sun, so the palette
# alone can make it glow; the game flips the LETRA tiles to other colours.
LOGO = (("LETRA", 30, 10), ("SOL", 70, 55))
LOGO_W, LOGO_H, LOGO_PITCH, SUN_FILL = 36, 40, 40, 11


def logo_shadow(x, y):
    rect(x + 3, y + 3, LOGO_W, LOGO_H, DARK)


def logo_tile(x, y, ch, fill):
    box(x, y, LOGO_W, LOGO_H, fill, WHITE)
    if fill != SUN_FILL:
        glyph(x + 10, y + 8, huge(ch), DARK)
    glyph(x + 8, y + 6, huge(ch), DARK if fill == SUN_FILL else WHITE)


# The title's buttons, where the loading tiles were: a key, then what it does.
# The game draws them again when one is chosen, and writes ON or OFF at
# MUSIC_STATE_X.
BUTTON_Y, BUTTON_W, BUTTON_H = 168, 56, 15
BUTTON_X = (70, 130)
BUTTON_LABELS = (("F1", "♪"), ("F2", "ABOUT"))
MUSIC_STATE_X = BUTTON_X[0] + 4 + 5 * 6


# The bottom line. The game draws it, because it is another one each time.
CREDIT_Y = 196
CREDIT_LIMIT = 40  # characters of 6 pixels, with a margin


def credits_of(version, limit):
    """The lines for the bottom of the title: "msx2" or "msx1", in data/text.toml."""
    path = Path(__file__).resolve().parent.parent / "data/text.toml"
    lines = tomllib.loads(path.read_text(encoding="utf-8"))["title"][version]
    if not lines:
        sys.exit(f"data/text.toml, [title] {version}: at least one line is needed.")
    for n, line in enumerate(lines, 1):
        where = f"data/text.toml, [title] {version}, line {n}"
        if len(line) > limit:
            sys.exit(f"{where}: {len(line)} characters, but only {limit} fit.")
        if bad := sorted(set(line) - set(FONT) - set(ACCENTS) - {" "}):
            sys.exit(f"{where}: no glyph for {bad}. Add it to tools/art.py.")
    return lines


def title_screen(lang=None):
    """`lang=None` is the ROM picture: the game draws the rest itself."""
    background()
    for word, x0, y in LOGO:
        for i, ch in enumerate(word):
            x = x0 + i * LOGO_PITCH
            fill = SUN_FILL if word == "SOL" else YELLOW if i % 2 else GREEN
            logo_shadow(x, y)
            logo_tile(x, y, ch, fill)
    mx, my, mw = 70, 106, 116
    box(mx, my, mw, 56, PANEL, GREY)
    for i, name in enumerate(("ENGLISH", "PORTUGUÊS", "ESPAÑOL")):
        y = my + 4 + i * 16
        on = lang is not None and i == LANGS[lang]["menu"]
        if on:
            rect(mx + 4, y, mw - 8, 16, WHITE)
        text(mx + 14, y + 5, str(i + 1), DARK if on else YELLOW)
        text(mx + 32, y + 5, name, DARK if on else WHITE)
    for x, (key, name) in zip(BUTTON_X, BUTTON_LABELS, strict=True):
        box(x, BUTTON_Y, BUTTON_W, BUTTON_H, PANEL, GREY)
        text(x + 4, BUTTON_Y + 4, key, YELLOW)
        text(x + 4 + (len(key) + 1) * 6, BUTTON_Y + 4, name, WHITE)
    if lang is not None:
        text(MUSIC_STATE_X, BUTTON_Y + 4, "ON", WHITE)
        line = credits_of("msx2", CREDIT_LIMIT)[0]
        centred(CREDIT_Y + 1, line, DARK)
        centred(CREDIT_Y, line, WHITE)


PX, PY, PW, PH = 28, 160, 200, 48


def game_screen(lang):
    t = LANGS[lang]
    background()
    keyboard(board(t["win"][-1], t["win"][:-1], t["win"][-1][:3]), t["rows"])
    header(lang, "4/6")


def confetti():
    """8x8 hardware sprites: at most 32 on screen and 8 on any line."""
    rng, spots, lines = random.Random(11), [], [0] * (H + 8)
    shapes = ("111 111", "1111 1111", "11 11 11 11", "111 111 111", "001 011 110 100")
    while len(spots) < 32:
        x, y = rng.randrange(4, W - 10), rng.randrange(20, 150)
        if GX - 8 < x < GX + 5 * PITCH or any(
            abs(x - a) < 11 and abs(y - b) < 11 for a, b in spots
        ):
            continue
        if max(lines[y : y + 8]) >= 8:
            continue
        for j in range(y, y + 8):
            lines[j] += 1
        spots.append((x, y))
        glyph(
            x,
            y,
            [[int(c) for c in r] for r in rng.choice(shapes).split()],
            rng.choice((GREEN, YELLOW, WHITE, 9, 11, 14)),
        )
    assert max(lines) <= 8


def win_screen(lang):
    t = LANGS[lang]
    background()
    board(t["win"][-1], t["win"])
    y = GY + 3 * PITCH - 1
    for x0, y0, w, h in (
        (GX - 2, y - 1, 112, 1),
        (GX - 2, y + 22, 112, 1),
        (GX - 3, y, 1, 22),
        (GX + 110, y, 1, 22),
    ):
        rect(x0, y0, w, h, WHITE)
    header(lang, "4/6", GREEN)
    confetti()
    box(PX, PY, PW, PH, PANEL, GREEN)
    centred(PY + 6, t["won"], WHITE, big, 12, 10)
    centred(PY + 26, t["stats"], YELLOW)
    centred(PY + 37, t["again"], WHITE)


def lose_screen(lang):
    t = LANGS[lang]
    guesses, answer = t["lose"]
    background()
    board(answer, guesses)
    header(lang, "X/6")
    box(PX, PY, PW, PH, PANEL, GREY)
    text(PX + 7, PY + 5, t["lost"], WHITE, big, 12)
    text(PX + 6, PY + 23, t["answer"], WHITE)
    for i, ch in enumerate(answer):
        tile(PX + 88 + i * PITCH, PY + 6, ch, GREEN)
    centred(PY + 37, t["again"], WHITE)


def clear():
    for row in px:
        row[:] = [0] * W


def palette(night=False):
    return [NIGHT.get(i, c) if night else c for i, c in enumerate(PAL)]


def game_background():
    """What the board is drawn over: scenery, logo and two empty boxes."""
    background()
    header()


def save(folder, name, draw, lang, night=False):
    from PIL import Image

    clear()
    draw(lang)
    img = Image.new("P", (W, H))
    img.putpalette([round(v * 255 / 7) for c in palette(night) for v in c])
    img.putdata([c for row in px for c in row])
    folder.mkdir(parents=True, exist_ok=True)
    img.save(folder / f"{name}.png")


if __name__ == "__main__":
    out = Path(__file__).resolve().parent.parent / "docs" / "design"
    for lang in LANGS:
        folder = out / lang.lower()
        save(folder, "title", title_screen, lang)
        save(folder, "game", game_screen, lang)
        save(folder, "win", win_screen, lang)
        save(folder, "lose", lose_screen, lang, night=True)
    print(f"Mock-ups redrawn in {out}")
