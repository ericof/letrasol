"""The files of the MSX1 version's disk: pictures, night tables and words."""

from pathlib import Path

import art_msx1
import build_msx1
import check_msx1
import ctypes
import pack_msx1
import pytest
import random
import struct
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
    data = (ROOT / f"msx1/gen/disk/WORDS.{lang.upper()}").read_bytes()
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


# The word search, in C


@pytest.fixture(scope="session")
def lib(compile_c):
    lib = compile_c("msx1/src/lexicon.c")
    lib.Lexicon_Accepts.restype = ctypes.c_bool
    lib.Lexicon_Answers.restype = ctypes.c_uint16
    return lib


def accepts(lib, data, word):
    return lib.Lexicon_Accepts(data, bytes(words.ALPHABET.index(ch) for ch in word))


def all_answers(lib, data):
    found = []
    for n in range(lib.Lexicon_Answers(data)):
        out = (ctypes.c_uint8 * 5)()
        lib.Lexicon_GetAnswer(data, ctypes.c_uint16(n), out)
        found.append("".join(words.ALPHABET[v] for v in out))
    return found


def neighbours(word):
    """The words just before and just after, in the order of the list."""
    for value in (words.code(word) - 1, words.code(word) + 1):
        if 0 <= value < 27**5:
            yield "".join(words.ALPHABET[value // 27**n % 27] for n in range(4, -1, -1))


@pytest.mark.parametrize("corners", [("AAAAA", "ZZZZZ"), ("AAAAB", "ZZZZY")])
def test_search(lib, tmp_path, corners):
    """The first and last words there can be are in the list, or near misses."""
    known = {*random_words(3000), *corners, "AAAET", "AAAEU", "NIÑOS", "ÑANDU"}
    answers = sorted({*sorted(known)[::7], *corners, "ÑANDU"}, key=words.code)
    data = build_msx1.pack_words(write_lists(tmp_path, answers, known))
    assert all(accepts(lib, data, w) for w in known)
    misses = {near for w in known for near in neighbours(w)} - known
    assert len(misses) > 5000
    assert not any(accepts(lib, data, w) for w in misses)
    assert not accepts(lib, data, "NINOS")  # Ñ is not N
    assert all_answers(lib, data) == answers


def test_search_pairs_without_words(lib, tmp_path):
    data = build_msx1.pack_words(write_lists(tmp_path, ["PRAIA"], ["PRATO"]))
    assert accepts(lib, data, "PRAIA") and accepts(lib, data, "PRATO")
    others = {f"{a}{b}AIA" for a in words.ALPHABET for b in words.ALPHABET}
    assert not any(accepts(lib, data, w) for w in others - {"PRAIA"})


def test_only_answers_accepts_anything(lib, tmp_path):
    data = build_msx1.pack_words(write_lists(tmp_path, ["PRAIA"]))
    assert accepts(lib, data, "XXXXX")


@pytest.mark.parametrize("lang", LANGS)
def test_search_finds_every_answer_on_the_disk(lib, lang):
    data = (ROOT / f"msx1/gen/disk/WORDS.{lang.upper()}").read_bytes()
    answers = words.read(ROOT / "data/words" / lang / "answers.txt")
    assert all_answers(lib, data) == sorted(answers, key=words.code)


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


def test_night_leaves_the_text_at_the_top():
    """scene.c skips these lines, so their sky must be the same day and night."""
    files = build_msx1.game_files()
    for n, (_, y) in enumerate(build_msx1.positions()):
        if y < 16:
            day = files["GAME.DAY"][n]
            assert files["NIGHT.TAB"][day] == day


def test_night_clash_is_an_error(monkeypatch):
    """Black hills would share a day colour with a sky that turns blue."""
    monkeypatch.setattr(build_msx1, "FAR_HILLS_NIGHT", BLACK)
    with pytest.raises(SystemExit, match="83 strips"):
        build_msx1.game_files()


# The tables of the program


def shown_line(patterns, colours, line):
    """The 16 pixels of a tile's first two strips."""
    fill, ink = colours[line] & 0x0F, colours[line] >> 4
    return [
        ink if patterns[strip * 20 + line] & 0x80 >> i else fill
        for strip in (0, 1)
        for i in range(8)
    ]


@pytest.mark.parametrize("kind", build_msx1.SHADES)
def test_tiles_are_the_drawing(kind):
    """The letters and colours of the game, put together, against the mock-ups."""
    _, colours = build_msx1.flip_tables()
    colours = colours[list(build_msx1.SHADES).index(kind) * 4 * 20 :]
    for ch in "AWQ" if kind != "EMPTY" else " ":
        art_msx1.tile(0, 0, ch.strip(), kind.lower())
        patterns = build_msx1.tile_letter(ch) if ch != " " else [0] * 40
        for line in range(1, 19):  # the first and last have round corners
            # The line under a typed letter is a pixel wider in the game.
            drawn = art_msx1.col[line][1:16]
            assert shown_line(patterns, colours, line)[1:] == drawn, (ch, line)


def test_flip_shrinks_to_the_middle():
    lines, colours = build_msx1.flip_tables()
    assert lines[:20] == list(range(20))
    correct = colours[list(build_msx1.SHADES).index("CORRECT") * 4 * 20 :]
    for n, height in enumerate(build_msx1.HEIGHTS):
        top = (20 - height) // 2
        filled = [y for y in range(20) if correct[n * 20 + y] & 0x0F != BLACK]
        assert filled == list(range(top, top + height))


def test_small_letters_are_the_drawing():
    for ch in "AQ5!":
        art_msx1.rect(0, 0, 8, 16, BLACK)
        art_msx1.glyphs(0, 3, ch, art_msx1.WHITE)
        drawn = [
            build_msx1.bits([dot != BLACK for dot in art_msx1.col[y][:8]])
            for y in range(build_msx1.SMALL_ROWS)
        ]
        assert build_msx1.small_letter(ch) == drawn, ch


@pytest.mark.parametrize(("accented", "plain"), ["ÊE", "ÇC", "ÃA"])
def test_small_accents_leave_the_letter(accented, plain):
    marked, bare = (build_msx1.small_letter(ch) for ch in (accented, plain))
    assert marked[3:10] == bare[3:10]
    assert any(marked[:3] + marked[10:])


# The check of the build


def build_map(program, variables):
    """The two lines of SDCC's map that matter."""
    data = check_msx1.START + program
    return f"     {data:08X}  s__DATA\n     {data + variables:08X}  s__HEAP\n"


@pytest.fixture
def disk(tmp_path):
    for path in (ROOT / "msx1/gen/disk").iterdir():
        (tmp_path / path.name).write_bytes(path.read_bytes())
    for name in ("LETRASOL.BIN", "AUTOEXEC.BAS"):
        (tmp_path / name).write_bytes(b"x")
    return tmp_path


def test_good_build(disk):
    limits = check_msx1.PROGRAM_LIMIT, check_msx1.VARIABLES_LIMIT
    assert check_msx1.check(build_map(*limits), disk)[0] == []


@pytest.mark.parametrize(
    ("program", "variables", "problem"),
    [
        (check_msx1.PROGRAM_LIMIT + 1, 0, "The program takes"),
        (0, check_msx1.VARIABLES_LIMIT + 1, "The space for variables takes"),
    ],
)
def test_build_over_budget(disk, program, variables, problem):
    (found,) = check_msx1.check(build_map(program, variables), disk)[0]
    assert found.startswith(problem)


def test_build_with_bad_disk(disk):
    (disk / "TITLE.PAT").write_bytes(b"old")
    (disk / "WORDS.ES").unlink()
    (disk / "LETRASOL.BIN").unlink()
    (disk / "big").write_bytes(bytes(check_msx1.DISK_LIMIT))
    problems = check_msx1.check(build_map(1, 1), disk)[0]
    found = [problem.split()[0] for problem in problems]
    assert found == ["TITLE.PAT", "WORDS.ES", "LETRASOL.BIN", "The"]


# The disk


def hex_file(parts):
    """An Intel HEX file with these {address: bytes}."""
    lines = []
    for at, data in parts.items():
        record = bytes([len(data)]) + at.to_bytes(2, "big") + b"\0" + data
        lines.append(f":{record.hex()}{-sum(record) & 0xFF:02x}")
    return "\n".join([*lines, ":00000001ff"])


LOADER = hex_file({0x8800: b"\x18\x02\0\0\xf3", 0xD800: b"KERNEL"})


def read_disk(image):
    """{name: bytes} from a disk image, following the chain of each file."""
    size, cluster, reserved, fats, entries, sectors = struct.unpack_from(
        "<HBHBHH", image, 11
    )
    fat_sectors = struct.unpack_from("<H", image, 22)[0]
    assert len(image) == size * sectors
    fat = image[size * reserved :]
    assert fat[: size * fat_sectors] == fat[size * fat_sectors :][: size * fat_sectors]
    directory = size * (reserved + fats * fat_sectors)
    data = directory + entries * 32
    found = {}
    for n in range(entries):
        entry = image[directory + 32 * n :][:32]
        if entry[0] == 0:
            break
        at, length = struct.unpack_from("<HI", entry, 26)
        content = b""
        while at < 0xFF8:
            content += image[data + (at - 2) * cluster * size :][: cluster * size]
            pair = int.from_bytes(fat[at * 3 // 2 :][:2], "little")
            at = pair >> 4 if at % 2 else pair & 0xFFF
        name = f"{entry[:8].decode().rstrip()}.{entry[8:11].decode().rstrip()}"
        found[name] = content[:length]
    return found


def test_disk_image_holds_the_files():
    files = pack_msx1.contents(LOADER, bytes(range(256)) * 40)
    image = pack_msx1.disk_image(files)
    assert len(image) == 720 * 1024
    assert read_disk(image) == files
    assert list(files)[:2] == ["AUTOEXEC.BAS", "LETRASOL.BIN"]
    assert not {"MSXDOS.SYS", "COMMAND.COM"} & set(files)


def test_disk_that_is_too_full():
    with pytest.raises(SystemExit, match="do not fit"):
        pack_msx1.disk_image({"BIG.BIN": bytes(720 * 1024)})


def test_program_for_bload():
    data = pack_msx1.program(LOADER, b"GAME")
    kind, start, end, run = struct.unpack_from("<BHHH", data)
    assert (kind, start, run) == (0xFE, 0x8800, 0x8800)
    memory = data[7:]
    assert end == start + len(memory) - 1
    assert memory[:5] == b"\x18\x02\x04\0\xf3"  # with the size of the game
    assert memory[0x180:0x186] == b"KERNEL"
    assert memory[0x300:] == b"GAME"


@pytest.mark.parametrize(
    ("loader", "game", "problem"),
    [
        (hex_file({0x8980: b"x"}), b"", "8980h"),
        (hex_file({0xDA00: b"x"}), b"", "DA00h"),
        (LOADER, bytes(0xD800 - 0x8B00 + 1), "too many"),
        (LOADER.replace("f3", "f4"), b"", "checksum"),
    ],
)
def test_program_that_cannot_load(loader, game, problem):
    with pytest.raises(SystemExit, match=problem):
        pack_msx1.program(loader, game)


def test_addresses_agree():
    """The loader, the packer and the game each write these down."""
    loader = (ROOT / "msx1/boot/loader.asm").read_text()
    for name in ("KERNEL", "IMAGE", "KERNEL_AT", "GAME_AT"):
        assert f"{name:<9} = 0x{getattr(pack_msx1, name):04X}" in loader
    places = (ROOT / "msx1/src/places.h").read_text()
    words_at = check_msx1.START + check_msx1.PROGRAM_LIMIT + check_msx1.VARIABLES_LIMIT
    assert f"PLACE_WORDS ((u8*)0x{words_at:04X})" in places
