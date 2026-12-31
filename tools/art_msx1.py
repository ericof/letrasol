"""LETRASOL for MSX1: mock-ups that obey SCREEN 2 and the TMS9918.

256x192, 15 fixed colours, two colours in every 8x1 strip, 32 one-colour sprites
of 16x16 with at most 4 on a line. Scenery gives way to whatever is in front of
it; a clash inside the interface is an error. Needs Pillow for the pictures.
"""

from collections import Counter
from pathlib import Path

import art
import math
import random
import sys


W, H = 256, 192
(
    BLACK,
    GREEN,
    LGREEN,
    BLUE,
    LBLUE,
    DRED,
    CYAN,
    RED,
    LRED,
    DYELLOW,
    LYELLOW,
    DGREEN,
    MAGENTA,
    GREY,
    WHITE,
) = range(1, 16)
RGB = [
    (0, 0, 0),
    (0, 0, 0),
    (33, 200, 66),
    (94, 220, 120),
    (84, 85, 237),
    (125, 118, 252),
    (212, 82, 77),
    (66, 235, 245),
    (252, 85, 84),
    (255, 121, 120),
    (212, 193, 84),
    (230, 206, 128),
    (33, 176, 59),
    (201, 91, 186),
    (204, 204, 204),
    (255, 255, 255),
]
SKY, HILLS, UI = 0, 5, 10
HORIZON = 118

col = [[0] * W for _ in range(H)]
pri = [[0] * W for _ in range(H)]
sprites = []


def put(x, y, c, p=UI):
    if 0 <= x < W and 0 <= y < H and p >= pri[y][x]:
        col[y][x], pri[y][x] = c, p


def rect(x, y, w, h, c, p=UI):
    for j in range(y, y + h):
        for i in range(x, x + w):
            put(i, j, c, p)


def bits(x, y, g, ink):
    """`ink` is a colour, or a function from line to colour: each line may differ."""
    for j, row in enumerate(g):
        for i, b in enumerate(row):
            if b:
                put(x + i, y + j, ink(j) if callable(ink) else ink)


def glyphs(x, y, s, ink, maker=art.small, step=6):
    for ch in s:
        if ch in art.ACCENTS:
            ch, marks = art.ACCENTS[ch]
            bits(
                x,
                y - 3,
                [[int(b) for b in r] for r in marks.split()],
                ink(0) if callable(ink) else ink,
            )
        if ch != " ":
            bits(x, y, maker(ch), ink)
        x += step


def centred(y, s, ink, maker=art.small, step=6, width=5):
    glyphs((W - (len(s) - 1) * step - width) // 2, y, s, ink, maker, step)


def scenery(night=False):
    sprites.clear()
    for j in range(H):
        for i in range(W):
            col[j][i], pri[j][i] = BLACK, SKY
    ramp = (
        [BLACK, BLACK, BLUE, BLUE, LBLUE]
        if night
        else [BLACK, BLUE, MAGENTA, DRED, RED, LRED, DYELLOW]
    )
    for y in range(HORIZON):
        # The logo's lines stay black: text over a dither would leave streaks.
        t = max(0, (y - 16) / (HORIZON - 17)) ** 0.8 * (len(ramp) - 1)
        lo = min(int(t), len(ramp) - 2)
        for x in range(W):
            put(x, y, ramp[lo + (t - lo > (art.BAYER[y % 4][x % 4] + 0.5) / 16)], SKY)
    rng = random.Random(5)
    for _ in range(70 if night else 34):
        x, y = rng.randrange(W), int(rng.random() ** 1.5 * (90 if night else 40))
        if y > 17 or 40 < x < 80 or 180 < x < 222:
            put(x, y, rng.choice((WHITE, WHITE, GREY)), 1)
    disc, cx, cy, r = (WHITE if night else LYELLOW), 219, 98, 23
    for y in range(cy - r, HORIZON):
        half = int(math.sqrt(max(0, r * r - (y - cy) ** 2)))
        if not night and y > cy and (y - cy) % 5 == 0:
            continue
        rect(cx - half, y, 2 * half + 1, 1, disc, 3)
    if night:
        for x, y, w in ((209, 87, 6), (222, 82, 8), (214, 101, 9), (229, 96, 5)):
            for j in range(4):
                rect(x + (j in (0, 3)), y + j, w - 2 * (j in (0, 3)), 1, GREY, 3)
    sea = (BLUE, BLACK) if night else (MAGENTA, BLUE)
    for y in range(HORIZON, H):
        t = (y - HORIZON) / 26
        a, b = sea if t < 1 else ((BLACK, BLACK) if night else (BLUE, BLACK))
        t = t if t < 1 else (t - 1) * 0.75
        for x in range(W):
            put(x, y, b if t > (art.BAYER[y % 4][x % 4] + 0.5) / 16 else a, SKY)
    for y in range(HORIZON + 2, H, 3):
        for _ in range(5):
            rect(rng.randrange(W), y, rng.randrange(4, 12), 1, LBLUE, 1)
        half = max(5, 21 - (y - HORIZON) // 5)
        rect(
            cx - half + rng.randrange(-3, 4),
            y,
            2 * half,
            1,
            GREY if night else disc if y < HORIZON + 26 else LRED,
            2,
        )
    for x in range(W):
        far = (
            98
            - 12 * math.sin(x / 27 + 0.6)
            - 5 * math.sin(x / 11)
            + max(0, x - 170) * 1.2
        )
        near = 84 + 38 * ((x - 28) / 60) ** 2 + 2 * math.sin(x / 3)
        rect(x, int(far), 1, max(0, HORIZON - int(far)), BLUE if night else MAGENTA, 4)
        rect(x, int(near), 1, max(0, HORIZON - int(near)), BLACK, HILLS)
    for bx, top, lean in ((12, 76, 15), (247, 66, -12)):
        for y in range(top, H):
            u = (H - y) / (H - top)
            rect(int(bx + lean * u * u), y, 4 if u < 0.5 else 3, 1, BLACK, HILLS)
        for ang in (-2.95, -2.35, -1.75, -1.15, -0.55, 0.05):
            for s in range(68):
                d = s / 2
                x, y = (
                    int(bx + lean + 1 + math.cos(ang) * d),
                    int(top + math.sin(ang) * d * 0.75 + d * d / 52),
                )
                for k in range(int(6 * math.sin(math.pi * d / 36)) + 1 if s > 6 else 1):
                    if x % 2 == 0 or k < 2:
                        put(x, y + k, BLACK, HILLS)


# A line of a tile may have its own colour, so tiles get a lit top and a dark foot.
def shade(top, body, foot, height):
    return lambda j: top if j < 2 else foot if j >= height - 3 else body


def tile(x, y, ch, kind):
    """22x20 in a 24-pixel cell. The 10-pixel letter sits in the first two
    columns of 8 and the gap in the third, so no strip needs three colours."""
    fill, ink = {
        "empty": (lambda j: BLACK, WHITE),
        "typed": (lambda j: BLACK, WHITE),
        "absent": (shade(WHITE, GREY, GREY, 20), BLACK),
        "misplaced": (shade(LYELLOW, DYELLOW, DYELLOW, 20), BLACK),
        "correct": (shade(LGREEN, GREEN, DGREEN, 20), BLACK),
    }[kind]
    for j in range(20):
        inset = 1 if j in (0, 19) else 0
        rect(x + inset, y + j, 22 - 2 * inset, 1, fill(j))
    if kind == "typed":
        rect(x + 1, y + 18, 20, 1, WHITE)
    if ch:
        bits(x + 6, y + 3, art.big(ch), ink)


KIND = {art.GREY: "absent", art.YELLOW: "misplaced", art.GREEN: "correct"}
BX, BY = 72, 19


def board(answer, guesses, typing=""):
    keys = {}
    for row in range(6):
        word = (
            guesses[row]
            if row < len(guesses)
            else typing
            if row == len(guesses)
            else ""
        )
        marks = art.score(word, answer) if row < len(guesses) else []
        for i in range(5):
            ch = word[i : i + 1]
            tile(
                BX + i * 24,
                BY + row * 22,
                ch,
                KIND[marks[i]] if marks else "typed" if ch else "empty",
            )
            if marks and ("absent", "misplaced", "correct").index(KIND[marks[i]]) >= (
                "absent",
                "misplaced",
                "correct",
            ).index(keys.get(ch, "absent")):
                keys[ch] = KIND[marks[i]]
    return keys


def panel(x, w, edge=None):
    rect(x, 152, w, 40, BLACK)
    if edge:
        rect(x, 152, w, 1, edge)
        rect(x, 191, w, 1, edge)
        rect(x, 152, 2, 40, edge)
        rect(x + w - 2, 152, 2, 40, edge)


def keyboard(keys, rows):
    """Ink and gaps are both black, which leaves one free colour for each key."""
    panel(40, 176)

    def key(x, y, w, s):
        kind = keys.get(s)
        fill = {None: WHITE, "absent": BLACK, "misplaced": DYELLOW, "correct": GREEN}[
            kind
        ]
        rect(x + 1, y, w - 2, 11, fill)
        glyphs(
            x + (w - 6 * len(s) + 1) // 2, y + 2, s, BLUE if kind == "absent" else BLACK
        )

    for r, letters in enumerate(rows[:2]):
        for i, ch in enumerate(letters):
            key(48 + 8 * (10 - len(letters)) + i * 16, 155 + r * 12, 16, ch)
    key(48, 179, 24, "OK")
    for i, ch in enumerate(rows[2]):
        key(72 + i * 16, 179, 16, ch)
    key(184, 179, 24, "DEL")


def header(lang, count, ink=WHITE):
    centred(
        2,
        "LETRASOL",
        lambda j: WHITE if j < 6 else LYELLOW if j < 10 else DYELLOW,
        art.big,
        12,
        10,
    )
    glyphs(8, 5, lang, WHITE)
    glyphs(230, 5, count, ink)


CREDIT_Y = 180
CREDIT_LIMIT = 26  # characters of 6 pixels, in a black band 160 wide


def title(lang=None):
    """`lang=None` is the picture on the disk: the game marks the language."""
    scenery()
    for word, x0, y in (("LETRA", 32, 8), ("SOL", 72, 54)):
        for i, ch in enumerate(word):
            x = x0 + i * 40
            fill = (
                shade(WHITE, LYELLOW, DYELLOW, 40)
                if word == "SOL"
                else shade(LYELLOW, DYELLOW, DYELLOW, 40)
                if i % 2
                else shade(LGREEN, GREEN, DGREEN, 40)
            )
            rect(x + 3, y + 3, 37, 40, BLACK)
            for j in range(40):
                rect(x, y + j, 36, 1, fill(j))
                rect(x + 36, y + j, 4, 1, BLACK)
            bits(
                x + 8,
                y + 6,
                art.huge(ch),
                (lambda j: RED if j < 16 else DRED) if word == "SOL" else BLACK,
            )
    rect(64, 104, 128, 52, BLACK)
    for y in (104, 155):
        rect(64, y, 128, 1, GREY)
    rect(64, 104, 2, 52, GREY)
    rect(190, 104, 2, 52, GREY)
    for i, name in enumerate(("ENGLISH", "PORTUGUÊS", "ESPAÑOL")):
        y = 107 + i * 16
        on = lang is not None and i == art.LANGS[lang]["menu"]
        if on:
            rect(72, y, 112, 14, WHITE)
        glyphs(80, y + 4, str(i + 1), BLACK if on else DYELLOW)
        glyphs(98, y + 4, name, BLACK if on else WHITE)
    rect(48, 176, 160, 16, BLACK)
    if lang is not None:
        centred(CREDIT_Y, art.credits_of("msx1", CREDIT_LIMIT)[0], GREY)


def game(lang):
    t = art.LANGS[lang]
    scenery()
    keyboard(board(t["win"][-1], t["win"][:-1], t["win"][-1][:3]), t["rows"])
    header(lang, "4/6")
    sprites.append((
        BX + 72,
        BY + 66,
        [[int(6 <= i < 16 and 14 <= j < 16) for i in range(16)] for j in range(16)],
        CYAN,
    ))


def win(lang):
    t = art.LANGS[lang]
    scenery()
    board(t["win"][-1], t["win"])
    y = BY + 66
    for a, b, w, h in (
        (70, y - 2, 122, 1),
        (70, y + 21, 122, 1),
        (70, y - 1, 2, 22),
        (190, y - 1, 2, 22),
    ):
        rect(a, b, w, h, WHITE)
    header(lang, "4/6", LGREEN)
    panel(24, 208, GREEN)
    centred(
        155,
        t["won"],
        lambda j: WHITE if j < 6 else LYELLOW if j < 10 else DYELLOW,
        art.big,
        12,
        10,
    )
    centred(174, t["stats"], DYELLOW)
    centred(183, t["again"], WHITE)
    rng, lines = random.Random(3), Counter()
    for _ in range(5000):  # several scraps of paper in each sprite
        x, y = (
            rng.choice((rng.randrange(0, 54), rng.randrange(192, 240))),
            rng.randrange(18, 134),
        )
        if (
            len(sprites) == 32
            or any(lines[j] >= 4 for j in range(y, y + 16))
            or any(abs(x - s[0]) < 13 and abs(y - s[1]) < 13 for s in sprites)
        ):
            continue
        g = [[0] * 16 for _ in range(16)]
        for px, py in ((0, 1), (9, 0), (4, 8), (12, 11)):
            w, h = rng.choice(((3, 2), (2, 3), (4, 2), (2, 2)))
            for j in range(h):
                for i in range(w):
                    g[min(15, py + j)][min(15, px + i)] = 1
        for j in range(y, y + 16):
            lines[j] += 1
        sprites.append((x, y, g, rng.choice((LGREEN, LYELLOW, WHITE, CYAN, LRED))))


def lose(lang):
    t = art.LANGS[lang]
    guesses, answer = t["lose"]
    scenery(night=True)
    board(answer, guesses)
    header(lang, "X/6", LRED)
    panel(24, 216, GREY)
    glyphs(33, 156, t["lost"], lambda j: WHITE if j < 7 else GREY, art.big, 12)
    glyphs(32, 173, t["answer"], GREY)
    for i, ch in enumerate(answer):
        tile(112 + i * 24, 155, ch, "correct")
    centred(182, t["again"], WHITE)


def resolve():
    """Apply the two-colour rule. Returns how many strips of scenery gave way."""
    changed = 0
    for y in range(H):
        for x in range(0, W, 8):
            strip = list(zip(col[y][x : x + 8], pri[y][x : x + 8], strict=True))
            best = {}
            for c, p in strip:
                n, q = best.get(c, (0, 0))
                best[c] = (n + 1, max(p, q))
            if len(best) <= 2:
                continue
            # The front colour stays; among scenery behind it, the larger area wins.
            order = sorted(best, key=lambda c: (-best[c][1], -best[c][0]))
            order[1:] = sorted(
                order[1:], key=lambda c: (-(best[c][1] >= UI), -best[c][0])
            )
            if best[order[2]][1] >= UI:
                sys.exit(f"Three interface colours at {x},{y}: {order}")
            keep = order[:2]
            for i, (c, _) in enumerate(strip):
                if c not in keep:
                    col[y][x + i], pri[y][x + i] = keep[1], best[keep[1]][1]
            changed += 1
    return changed


def finish(folder, name):
    from PIL import Image

    changed = resolve()
    assert all(
        len(set(col[y][x : x + 8])) <= 2 for y in range(H) for x in range(0, W, 8)
    )
    lines = Counter(j for s in sprites for j in range(s[1], s[1] + 16))
    assert len(sprites) <= 32 and max(lines.values(), default=0) <= 4
    shown = [row[:] for row in col]
    for x, y, g, c in reversed(sprites):
        for j in range(16):
            for i in range(16):
                if g[j][i] and x + i < W and y + j < H:
                    shown[y + j][x + i] = c
    img = Image.new("RGB", (W, H))
    img.putdata([RGB[c] for row in shown for c in row])
    folder.mkdir(parents=True, exist_ok=True)
    img.save(folder / f"{name}.png")
    print(
        f"{folder.name} {name}: {len(sprites)} sprites, "
        f"{changed} strips of scenery simplified"
    )


if __name__ == "__main__":
    out = Path(__file__).resolve().parent.parent / "docs" / "design" / "msx1"
    for lang in art.LANGS:
        for name, draw in (
            ("title", title),
            ("game", game),
            ("win", win),
            ("lose", lose),
        ):
            draw(lang)
            finish(out / lang.lower(), name)
