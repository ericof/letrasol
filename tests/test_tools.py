from pathlib import Path

import art
import art_msx1
import build_assets
import json
import music
import pages
import pytest
import re
import sfx
import words


ROOT = Path(__file__).resolve().parent.parent


def test_normalise():
    assert [words.normalise(w) for w in ("lápis", "irmão", "niños", "dança")] == [
        "LAPIS",
        "IRMAO",
        "NIÑOS",
        "DANCA",
    ]


def test_bad_word_names_the_line(tmp_path):
    path = tmp_path / "answers.txt"
    path.write_text("praia\n# note\npraias\n", encoding="utf-8")
    with pytest.raises(SystemExit, match=r"answers.txt:3: 'praias'"):
        words.read(path)


def test_generated_files_are_current():
    for name, data in build_assets.build().items():
        assert (ROOT / "gen" / name).read_bytes() == data, (
            f"gen/{name} is out of date: run `make assets`"
        )


@pytest.mark.parametrize("night", [False, True])
def test_palette_fits_the_vdp(night):
    palette = art.palette(night)
    assert len(palette) == 16 and all(
        0 <= level <= 7 for colour in palette for level in colour
    )


def test_night_leaves_the_interface_alone():
    assert art.palette(True)[:6] == art.palette(False)[:6]


@pytest.mark.parametrize(
    ("version", "limit"),
    [("msx2", art.CREDIT_LIMIT), ("msx1", art_msx1.CREDIT_LIMIT)],
)
def test_title_credits_come_from_the_texts(version, limit):
    lines = art.credits_of(version, limit)
    texts = (ROOT / "data/text.toml").read_text("utf-8")
    assert lines and all(f'"{line}"' in texts for line in lines)
    code, head = build_assets.credits_text(version, limit)
    assert f"#define CREDIT_COUNT          {len(lines)}\n" in head
    assert all(f"// {line}\n" in code for line in lines)
    with pytest.raises(SystemExit, match="fit"):
        art.credits_of(version, max(map(len, lines)) - 1)


def test_title_credits_need_glyphs(monkeypatch):
    monkeypatch.delitem(art.FONT, "M")
    with pytest.raises(SystemExit, match=r"line 1: no glyph for \['M'\]"):
        art.credits_of("msx2", art.CREDIT_LIMIT)


def test_logo_fits_its_page():
    assert build_assets.LOGO_LINES <= 256
    assert len(
        build_assets.picture(build_assets.draw_logo, build_assets.LOGO_LINES)
    ) == (build_assets.LOGO_LINES * 128)
    assert len(art.px) == art.H, "the canvas must shrink back after a tall picture"


def test_logo_has_every_tile_it_flips_to():
    """src/logo.c shows LETRA in green and grey, and E and R in yellow."""
    slots = build_assets.logo_slots()
    word = build_assets.LOGO_WORD
    shown = {(0, i) for i in range(5)} | {(2, i) for i in range(5)} | {(1, 1), (1, 3)}
    for f, i in shown:
        assert slots[f * len(word) + i] != 255, (f, word[i])


def sfx_frames(tones, volumes):
    return [
        {"toneOn": True, "tone": t, "noiseOn": False, "noise": 0, "volume": v}
        for t, v in zip(tones, volumes, strict=True)
    ]


def test_about_page():
    page = {"on": "ON", "off": "OFF", "lines": ["# HI", "[green] GOOD", "V{version}"]}
    code, head = build_assets.about_text(page, "20261228.1")
    assert "#define ABOUT_LINES           3" in head
    yellow, white = (
        build_assets.INKS.index(art.YELLOW),
        build_assets.INKS.index(art.WHITE),
    )
    assert f"g_AboutInk[] = {{ {yellow}, {white}, {white} }}" in code
    assert f"g_AboutSquare[] = {{ 0, {art.GREEN}, 0 }}" in code
    assert "// GOOD\n" in code  # the colour's name is not text
    assert "// V20261228.1\n" in code


@pytest.mark.parametrize(
    ("line", "fits"),
    [("X" * 38, True), ("X" * 39, False), ("[grey] " + "X" * 36, False)],
)
def test_about_lines_must_fit(line, fits):
    page = {"on": "ON", "off": "OFF", "lines": [line]}
    if fits:
        build_assets.about_text(page, "")
    else:
        with pytest.raises(SystemExit, match="fit"):
            build_assets.about_text(page, "")


@pytest.mark.parametrize(
    ("version", "good"),
    [
        ("20261228.1", True),
        ("20270101.12", True),
        ("0.1.0", False),
        ("20261228", False),
        ("20261228.0", True),
        ("2026-12-28.1", False),
        ("20261328.1", False),
        ("20260230.1", False),
    ],
)
def test_version_is_calver(version, good):
    if good:
        assert build_assets.game_version(version) == version
    else:
        with pytest.raises(SystemExit, match="YYYYMMDD"):
            build_assets.game_version(version)


def test_pages_releases(tmp_path):
    for folder in ("main", "20261228.1", "20261228.10", "20270101.2", "notes"):
        (tmp_path / folder).mkdir()
        (tmp_path / folder / pages.ROM).write_bytes(folder.encode())
    (tmp_path / "20270101.2" / pages.DISK).write_bytes(b"disk")
    table = pages.releases(tmp_path, "https://example.org/letrasol/")
    rows = table.splitlines()[2:]
    assert [row.split(" | ")[0] for row in rows] == [
        "| **20270101.2** (latest)",
        "| 20261228.10",
        "| 20261228.1",
    ]
    assert "notes" not in table
    rom = "https://example.org/letrasol/20261228.1/letrasol.rom"
    assert f"ROM={rom}&CARTRIDGE1_FORMAT=ASCII8" in rows[2]
    assert "/releases/tag/20261228.1)" in rows[2]
    disk = "https://example.org/letrasol/20270101.2/letrasol.dsk"
    assert f"MACHINE=MSX1A&DISK={disk})" in rows[0]
    assert "letrasol.dsk" not in rows[1] + rows[2]


@pytest.mark.parametrize(
    "with_disk,latest",
    [
        (("main", "20261228.1", "20270101.1"), b"20270101.1"),
        # The newest release that has it, and before that, the development build.
        (("main", "20261228.1"), b"20261228.1"),
        (("main",), b"main"),
    ],
)
def test_pages_latest(tmp_path, with_disk, latest):
    for folder in ("main", "20261228.1", "20270101.1"):
        (tmp_path / folder).mkdir()
        (tmp_path / folder / pages.ROM).write_bytes(folder.encode())
        if folder in with_disk:
            (tmp_path / folder / pages.DISK).write_bytes(folder.encode())
    pages.copy_latest(tmp_path)
    assert (tmp_path / "latest" / pages.ROM).read_bytes() == b"20270101.1"
    assert (tmp_path / "latest" / pages.DISK).read_bytes() == latest


def test_pages_releases_before_the_first_release(tmp_path):
    (tmp_path / "main").mkdir()
    (tmp_path / "main" / pages.ROM).write_bytes(b"main")
    assert pages.releases(tmp_path, "https://example.org/") == "No release yet.\n"
    pages.copy_latest(tmp_path)
    assert not (tmp_path / "latest").exists()


def test_pages_development():
    text = pages.development("0123456789abcdef")
    assert (
        "[`0123456`](https://github.com/ericof/letrasol/commit/0123456789abcdef)"
        in text
    )


def test_sfx_stream_matches_msxdevstudio():
    """The bytes MSXDEVStudio exports for its demo's "shoot" effect."""
    frames = sfx_frames(range(180, 363, 26), (13, 11, 10, 8, 7, 5, 3, 2))
    assert bytes(sfx.stream(frames)).hex(" ") == (
        "ed b4 00 00 ab ce 00 aa e8 00 a8 02 01 a7 1c 01 a5 36 01 a3 50 01 "
        "a2 6a 01 d0 20"
    )


def test_sfx_bank_offsets():
    """Each offset counts from the high byte of its own entry."""
    one, two = sfx_frames([100], [9]), sfx_frames([100, 100], [9, 5])
    data = sfx.bank([("one", 8, one), ("two", 8, two)])
    first, second = data[1] | data[2] << 8, data[3] | data[4] << 8
    assert data[0] == 2
    assert data[2 + first :][:2] == bytes(sfx.stream(one)[:2])
    assert data[4 + second :] == bytes(sfx.stream(two))


def test_sfx_rejects_a_bad_frame(tmp_path):
    path = tmp_path / "bad.sfx.json"
    frame = {"toneOn": True, "tone": 100, "noiseOn": False, "noise": 0, "volume": 16}
    path.write_text(json.dumps({"effects": [{"name": "loud", "frames": [frame]}]}))
    with pytest.raises(SystemExit, match=r"effect 0 \(loud\), frame 0: volume 16"):
        sfx.load(path)


def test_music_notes():
    notes = music.parse("a4:1 c5:2 r:4 bb3:1 f#2:16", "test")
    assert notes == [(69, 1), (72, 2), (None, 4), (58, 1), (42, 16)]
    assert music.period(69) == 254  # 440 Hz


@pytest.mark.parametrize(
    ("voices", "error"),
    [
        (('form = "A"', "[piece.A]", 'melody = "h4:1"', 'bass = "c3:1"'), "'h4:1'"),
        (('form = "A"', "[piece.A]", 'melody = "c4:2"', 'bass = "c3:1"'), "the same"),
        (('form = "AB"', "[piece.A]", 'melody = "c4:1"', 'bass = "c3:1"'), "B, which"),
    ],
)
def test_music_errors(tmp_path, voices, error):
    path = tmp_path / "music.toml"
    lines = ["[[piece]]", 'name = "x"', "speed = 8", *voices]
    path.write_text("\n".join(lines) + "\n")
    with pytest.raises(SystemExit, match=error):
        music.load(path)


def test_music_form(tmp_path):
    path = tmp_path / "music.toml"
    lines = ["[[piece]]", 'name = "x"', "speed = 8", 'form = "ABA"']
    lines += ["[piece.A]", 'melody = "a4:2"', 'bass = "a2:2"']
    lines += ["[piece.B]", 'melody = "b4:1 r:1"', 'bass = "b2:2"']
    path.write_text("\n".join(lines) + "\n")
    [(name, speed, voices)] = music.load(path)
    assert (name, speed) == ("x", 8)
    assert voices["melody"] == [(69, 2), (71, 1), (None, 1), (69, 2)]
    assert voices["bass"] == [(45, 2), (47, 2), (45, 2)]


def test_music_pack():
    pieces = [("x", 8, {"melody": [(69, 2), (None, 1)], "bass": [(45, 3)]})]
    data, starts, tones = music.pack(pieces)
    assert tones == [music.period(45), music.period(69)]  # low to high
    assert data == bytes([2, 2, music.REST, 1, music.END, 1, 3, music.END])
    assert starts == [[0, 5]]


def test_project_files_agree():
    """The IDE writes project_config.js from letrasol.msxproj. Both must match."""
    project = json.loads((ROOT / "letrasol.msxproj").read_text(encoding="utf-8"))
    config = (ROOT / "project_config.js").read_text(encoding="utf-8")
    modules = json.loads(re.search(r"^ProjModules = (\[.*?\]);", config, re.M).group(1))
    raw = re.findall(r'segment:(\d+), file:"([^"]+)"', config)
    assert modules == project["projModules"]
    assert raw == [(str(e["segment"]), e["file"]) for e in project["files"]["rawFiles"]]
    assert f"ROMSize = {project['romSize']};" in config
