"""Word lists: reading, checking and packing.

A word is five letters from a 27-letter alphabet, so it is a number below
27**5 = 14,348,907 and fits in 3 bytes. They are stored high byte first, which
makes comparing bytes the same as comparing words alphabetically.

A packed file has the answers, then the accepted guesses starting on a fresh
segment. Each 8 KB segment holds 2730 words; the last 2 bytes are unused, so no
word is ever split between two segments.
"""

from pathlib import Path

import sys
import unicodedata


ALPHABET = "ABCDEFGHIJKLMNÑOPQRSTUVWXYZ"
LENGTH = 5
SEGMENT = 8192
PER_SEGMENT = SEGMENT // 3


def normalise(word):
    """Capitals without accents: 'lápis' -> 'LAPIS'. Ñ is a letter, so it stays."""
    out = ""
    for ch in unicodedata.normalize("NFC", word.upper()):
        out += ch if ch == "Ñ" else unicodedata.normalize("NFD", ch)[0]
    return out


def code(word):
    value = 0
    for ch in word:
        value = value * len(ALPHABET) + ALPHABET.index(ch)
    return value


def read(path):
    """The words of a list, normalised. Stops at the first problem."""
    found = {}
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        for raw in line.partition("#")[0].split():
            word = normalise(raw)
            if len(word) != LENGTH or set(word) - set(ALPHABET):
                sys.exit(f"{path}:{number}: '{raw}' is not a five-letter word.")
            found.setdefault(word)
    return list(found)


def segments(words):
    out = b""
    for start in range(0, len(words), PER_SEGMENT):
        chunk = b"".join(
            code(w).to_bytes(3, "big") for w in words[start : start + PER_SEGMENT]
        )
        out += chunk.ljust(SEGMENT, b"\xff")
    return out


def pack(folder):
    """Return (bytes, answers, first segment of accepted, accepted).

    Without accepted.txt the last number is 0, and the game takes any guess.
    """
    answers = sorted(read(folder / "answers.txt"), key=code)
    if not answers:
        sys.exit(f"{folder}/answers.txt has no words.")
    data = segments(answers)
    first = len(data) // SEGMENT
    extra = folder / "accepted.txt"
    accepted = sorted({*answers, *read(extra)}, key=code) if extra.exists() else []
    return data + segments(accepted), len(answers), first, len(accepted)


def main():
    """Filter any word list down to a sorted accepted.txt, on standard output."""
    if len(sys.argv) != 2:
        sys.exit("usage: python tools/words.py SOURCE.txt > data/words/pt/accepted.txt")
    keep = set()
    for raw in Path(sys.argv[1]).read_text(encoding="utf-8").split():
        raw = raw.partition("/")[0]  # Hunspell .dic files put flags after a slash
        word = normalise(raw)
        # Lower case only: skips names and abbreviations.
        if len(word) == LENGTH and raw.islower() and not set(word) - set(ALPHABET):
            keep.add(word)
    print("\n".join(sorted(keep, key=code)))
    print(f"{len(keep)} words", file=sys.stderr)


if __name__ == "__main__":
    main()
