"""The files of the MSX1 version's disk: pictures, night tables and words."""

from pathlib import Path

import art_msx1
import build_msx1
import pytest
import random
import words


ROOT = Path(__file__).resolve().parent.parent
LANGS = ("en", "pt", "es")
BLACK = art_msx1.BLACK


def unpack(data):
    """(words, answers, flags) of a word file, read the way the MSX will."""
    number = lambda at: int.from_bytes(data[at : at + 2], "little")
    assert data[:2] == b"L1"
    count, answer_count = number(3), number(5)
    first = 7 + 730 * 2
    found = []
    for pair in range(729):
        at, end = (first + number(7 + 2 * (pair + n)) for n in (0, 1))
        value = 0
        while at < end:
            step = data[at]
            at += 1
            if step & 0x80:
                step = (step & 0x7F) << 8 | data[at]
                at += 1
            value += step
            letters = (
                pair // 27,
                pair % 27,
                value // 729,
                value // 27 % 27,
                value % 27,
            )
            found.append("".join(words.ALPHABET[n] for n in letters))
        assert at == end
    assert len(found) == count
    bits = data[first + number(7 + 2 * 729) :]
    assert len(bits) == -(-count // 8)
    answers = [w for n, w in enumerate(found) if bits[n // 8] >> n % 8 & 1]
    assert len(answers) == answer_count
    return found, answers, data[2]


def write_lists(folder, answers, accepted=None):
    (folder / "answers.txt").write_text("\n".join(answers), encoding="utf-8")
    if accepted is not None:
        (folder / "accepted.txt").write_text("\n".join(accepted), encoding="utf-8")
    return folder


def random_words(count):
    rng = random.Random(1)  # noqa: S311
    found = set()
    while len(found) < count:
        found.add("".join(rng.choices(words.ALPHABET, k=words.LENGTH)))
    return sorted(found, key=words.code)


def pixels(files, name):
    """A picture as 192 lines of 256 colours, from its patterns and colours."""
    lines = [[0] * 256 for _ in range(192)]
    pairs = zip(files[f"{name}.PAT"], files[f"{name}.COL"], strict=True)
    for (x, y), (pattern, colours) in zip(build_msx1.positions(), pairs, strict=True):
        for i in range(8):
            ink = pattern & 0x80 >> i
            lines[y][x + i] = colours >> 4 if ink else colours & 0x0F
    return lines


def test_generated_files_are_current():
    for name, data in build_msx1.build().items():
        assert (ROOT / "msx1/gen" / name).read_bytes() == data, (
            f"msx1/gen/{name} is out of date: run `make assets`"
        )


# Words


@pytest.mark.parametrize("lang", LANGS)
def test_word_file_gives_back_the_lists(lang):
    folder = ROOT / "data/words" / lang
    answers = sorted(words.read(folder / "answers.txt"), key=words.code)
    extra = folder / "accepted.txt"
    accepted = words.read(extra) if extra.exists() else []
    # The committed file, which is what goes on the disk.
    data = (ROOT / f"msx1/gen/WORDS.{lang.upper()}").read_bytes()
    assert unpack(data) == (
        sorted({*answers, *accepted}, key=words.code),
        answers,
        int(extra.exists()),
    )


def test_word_file_with_accepted_words(tmp_path):
    # The first and last words there can be, Ñ, and both sizes of difference:
    # AAAEU is 128 after AAAAA, AAAET 127.
    edges = ["AAAAA", "AAAES", "AAAET", "AAAEU", "NIÑOS", "ÑANDU", "ZZZZZ"]
    accepted = sorted({*random_words(3000), *edges}, key=words.code)
    answers = [*accepted[::7], "AAAAA", "ÑANDU", "ZZZZZ"]
    data = build_msx1.pack_words(write_lists(tmp_path, answers, accepted))
    expected = sorted(set(answers), key=words.code)
    assert unpack(data) == (accepted, expected, build_msx1.REFUSE_UNKNOWN)


@pytest.mark.parametrize(
    ("value", "packed"),
    [(0, "00"), (127, "7f"), (128, "80 80"), (19682, "cc e2")],
)
def test_difference(value, packed):
    assert build_msx1.difference(value).hex(" ") == packed


@pytest.mark.parametrize("lang", LANGS)
def test_words_fit_in_memory(lang):
    data = build_msx1.pack_words(ROOT / "data/words" / lang)
    assert len(data) <= build_msx1.WORDS_LIMIT


def test_too_many_words_says_how_many_to_remove(tmp_path):
    many = random_words(13000)
    with pytest.raises(SystemExit, match=r"Remove about \d+ words") as error:
        build_msx1.pack_words(write_lists(tmp_path, many[:1], many))
    remove = int(str(error.value).split("about ")[1].split()[0])
    # Following the advice is enough, give or take the size of what is removed.
    fewer = random.Random(2).sample(many, len(many) - remove - remove // 5)  # noqa: S311
    data = build_msx1.pack_words(write_lists(tmp_path, fewer[:1], fewer))
    assert len(data) <= build_msx1.WORDS_LIMIT


# Pictures


def test_two_colours_in_every_strip():
    for draw in (build_msx1.title_files, build_msx1.draw_game):
        draw()
        for x, y in build_msx1.positions():
            assert len(set(art_msx1.col[y][x : x + 8])) <= 2, (draw.__name__, x, y)


def test_title_is_the_drawing():
    files = build_msx1.title_files()
    assert pixels(files, "TITLE") == art_msx1.col


def test_game_is_the_drawing():
    """Only the sky at a tile's edge may differ: the game keeps it to one colour."""
    files = build_msx1.game_files()
    shown = pixels(files, "GAME")
    different = {
        (x, y)
        for y in range(192)
        for x in range(256)
        if shown[y][x] != art_msx1.col[y][x]
    }
    for x, y in different:
        assert build_msx1.cell(x - x % 8, y), (x, y)
        assert art_msx1.pri[y][x] < art_msx1.UI, (x, y)


def test_night_is_exact():
    """From the day code and the line alone, each pixel gets its night colour."""
    files = build_msx1.game_files()
    table = files["NIGHT.TAB"]
    changed = 0
    for n, (x, y) in enumerate(build_msx1.positions()):
        pattern, colours, day = (files[f"GAME.{k}"][n] for k in ("PAT", "COL", "DAY"))
        if day == 0:
            layers = art_msx1.pri[y][x : x + 8]
            assert max(layers) >= art_msx1.UI, (x, y)
            continue
        changed += 1
        dark = table[(256 if y >= art_msx1.HORIZON else 0) + day]
        assert dark, (x, y)
        if day & 0x0F == 0:  # a tile's edge: the tile stays, whatever its colour
            assert dark & 0x0F == 0 and colours & 0x0F == BLACK, (x, y)
            at = x if build_msx1.cell(x, y)[0] == 0 else x + 7
            sky = build_msx1.night(art_msx1.col[y][at], art_msx1.pri[y][at], y)
            assert dark >> 4 == sky, (x, y)
            continue
        for i in range(8):
            colour, layer = art_msx1.col[y][x + i], art_msx1.pri[y][x + i]
            shown = dark >> 4 if pattern & 0x80 >> i else dark & 0x0F
            assert shown == build_msx1.night(colour, layer, y), (x + i, y)
    assert changed > 3000


def test_night_clash_is_an_error(monkeypatch):
    """Black hills would share a day colour with a sky that turns blue."""
    monkeypatch.setattr(build_msx1, "FAR_HILLS_NIGHT", BLACK)
    with pytest.raises(SystemExit, match="83 strips"):
        build_msx1.game_files()
