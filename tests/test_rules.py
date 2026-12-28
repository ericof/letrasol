"""The C rules and word lookup, compiled for this computer and called from Python."""

from pathlib import Path

import ctypes
import pytest
import shutil
import subprocess
import words


ROOT = Path(__file__).resolve().parent.parent
ABSENT, MISPLACED, CORRECT = 1, 2, 3
READER = ctypes.CFUNCTYPE(
    None,
    ctypes.c_uint8,
    ctypes.c_uint16,
    ctypes.POINTER(ctypes.c_uint8),
    ctypes.c_uint8,
)


class Lexicon(ctypes.Structure):
    _fields_ = [
        ("answers_segment", ctypes.c_uint8),
        ("answers", ctypes.c_uint16),
        ("accepted_segment", ctypes.c_uint8),
        ("accepted", ctypes.c_uint16),
    ]


class Stats(ctypes.Structure):
    _fields_ = [
        ("played", ctypes.c_uint16),
        ("wins", ctypes.c_uint16),
        ("streak", ctypes.c_uint8),
        ("best", ctypes.c_uint8),
    ]


@pytest.fixture(scope="session")
def lib(tmp_path_factory):
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        pytest.skip("no C compiler")
    out = tmp_path_factory.mktemp("lib") / "game.so"
    sources = [ROOT / "src/rules.c", ROOT / "src/lexicon.c", ROOT / "tests/bank_host.c"]
    subprocess.run(
        [
            compiler,
            "-std=c11",
            "-Wall",
            "-Werror",
            "-shared",
            "-fPIC",
            "-o",
            out,
            *sources,
        ],
        check=True,
    )
    lib = ctypes.CDLL(str(out))
    lib.Rules_Score.restype = lib.Lexicon_Accepts.restype = ctypes.c_bool
    return lib


def letters(word):
    return (ctypes.c_uint8 * 5)(*(words.ALPHABET.index(c) for c in word))


@pytest.mark.parametrize(
    "guess, answer, marks",
    [
        ("PRAIA", "PRAIA", "CCCCC"),
        ("LIVRO", "PRAIA", ".M.M."),
        ("CARTA", "PRAIA", ".MM.C"),
        ("PEACE", "BEACH", ".CCC."),  # the second E has nothing left to match
        ("LLAMA", "PLAYA", ".CC.C"),
        ("GHOST", "NIGHT", "MM..C"),
        ("SEÑOR", "SENOR", "CC.CC"),  # Ñ is not N
    ],
)
def test_score(lib, guess, answer, marks):
    out = (ctypes.c_uint8 * 5)()
    won = lib.Rules_Score(letters(guess), letters(answer), out)
    assert list(out) == [{".": ABSENT, "M": MISPLACED, "C": CORRECT}[m] for m in marks]
    assert won == (guess == answer)


def test_keys_keep_the_best_mark(lib):
    keys = (ctypes.c_uint8 * 27)()
    lib.Rules_MarkKeys(
        keys,
        letters("PEACE"),
        (ctypes.c_uint8 * 5)(ABSENT, CORRECT, CORRECT, CORRECT, ABSENT),
    )
    assert keys[words.ALPHABET.index("E")] == CORRECT
    assert keys[words.ALPHABET.index("P")] == ABSENT


def test_statistics(lib):
    stats = Stats()
    for won in (True, True, False, True):
        lib.Rules_Record(ctypes.byref(stats), won)
    assert (stats.played, stats.wins, stats.streak, stats.best) == (4, 3, 1, 2)


def test_lookup_across_segments(lib, tmp_path):
    every_sixth = [
        a + b + c + d + "A"
        for a in "ABÑ"
        for b in words.ALPHABET
        for c in words.ALPHABET
        for d in "ANZ"
    ]
    (tmp_path / "answers.txt").write_text("PRAIA NIÑOS ZZZZZ AAAAA", encoding="utf-8")
    (tmp_path / "accepted.txt").write_text("\n".join(every_sixth), encoding="utf-8")
    data, answers, first, accepted = words.pack(tmp_path)
    assert accepted > 2 * words.PER_SEGMENT  # the list really spans segments

    read = READER(
        lambda seg, off, to, n: (
            ctypes.memmove(to, data[seg * 8192 + off :][:n], n) and None
        )
    )
    lib.Host_SetReader(read)
    lexicon = ctypes.byref(Lexicon(0, answers, first, accepted))

    found = []
    for i in range(answers):
        out = (ctypes.c_uint8 * 5)()
        lib.Lexicon_GetAnswer(lexicon, ctypes.c_uint16(i), out)
        found.append("".join(words.ALPHABET[v] for v in out))
    assert found == ["AAAAA", "NIÑOS", "PRAIA", "ZZZZZ"]

    known = {*every_sixth, *found}
    assert all(lib.Lexicon_Accepts(lexicon, letters(w)) for w in known)
    assert not any(
        lib.Lexicon_Accepts(lexicon, letters(w))
        for w in ("AAAAB", "ÑZZZB", "ZZZZY", "CCCCC")
    )


def test_no_list_accepts_anything(lib):
    assert lib.Lexicon_Accepts(ctypes.byref(Lexicon(0, 1, 0, 0)), letters("XXXXX"))
