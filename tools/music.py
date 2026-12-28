"""The music of data/music.toml, packed for src/music.c. Standard library only.

Each voice becomes pairs of bytes: a note, then a length in sixteenths. A note
is 0 for a rest, or 1 and up for an entry of the tone table. END closes a voice.
"""

from pathlib import Path

import re
import sys
import tomllib


VOICES = ("melody", "bass")
REST, END = 0, 0xFF
CLOCK = 111861  # PSG clock / 16: tone period = CLOCK / frequency
SEMITONES = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
NOTE = re.compile(r"^(?:r|([a-g])(#|b)?([1-8])):(\d+)$")


def period(midi):
    """The PSG tone period of a MIDI note number, A4 = 69 = 440 Hz."""
    return round(CLOCK / (440 * 2 ** ((midi - 69) / 12)))


def parse(text, where):
    """(MIDI note or None for a rest, length) for each note of a voice."""
    notes = []
    for token in text.split():
        match = NOTE.match(token)
        if not match:
            sys.exit(f"{where}: cannot read {token!r}. Write it like g#5:2 or r:4.")
        name, accidental, octave, length = match.groups()
        if not 1 <= int(length) <= 255:
            sys.exit(f"{where}: {token!r} must last 1 to 255 sixteenths.")
        midi = None
        if name:
            shift = {"#": 1, "b": -1}.get(accidental, 0)
            midi = (int(octave) + 1) * 12 + SEMITONES[name] + shift
        notes.append((midi, int(length)))
    return notes


def section(piece, name, where):
    """{voice: notes} of one section, whose voices must last the same."""
    if name not in piece:
        sys.exit(f"{where}: the form names section {name}, which is missing.")
    voices = {v: parse(piece[name][v], f"{where}, {name}.{v}") for v in VOICES}
    lengths = {v: sum(n for _, n in notes) for v, notes in voices.items()}
    if len(set(lengths.values())) != 1:
        sys.exit(f"{where}, {name}: the voices must last the same: {lengths}.")
    return voices


def load(path):
    """The pieces, each as (name, speed, {voice: notes}), with the form unrolled."""
    pieces = []
    for n, piece in enumerate(tomllib.loads(Path(path).read_text("utf-8"))["piece"]):
        where = f"{path}, piece {n} ({piece['name']})"
        if not 1 <= piece["speed"] <= 255:
            sys.exit(f"{where}: speed must be 1 to 255 frames.")
        sections = {s: section(piece, s, where) for s in set(piece["form"])}
        voices = {v: [] for v in VOICES}
        for s in piece["form"]:
            for v in VOICES:
                voices[v] += sections[s][v]
        pieces.append((piece["name"], piece["speed"], voices))
    return pieces


def pack(pieces):
    """(the streams, where each piece's voices start, the tone table)."""
    used = sorted(
        {m for _, _, vs in pieces for notes in vs.values() for m, _ in notes} - {None}
    )
    if len(used) >= END:
        sys.exit("data/music.toml: too many different notes.")
    index = {m: i + 1 for i, m in enumerate(used)}
    data, starts = [], []
    for _, _, voices in pieces:
        where = []
        for voice in VOICES:
            where.append(len(data))
            for midi, length in voices[voice]:
                data += [REST if midi is None else index[midi], length]
            data.append(END)
        starts.append(where)
    return bytes(data), starts, [period(m) for m in used]
