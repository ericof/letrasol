"""Sound effects: MSXDEVStudio's SFX files, packed as an ayFX bank.

The file is the one MSXDEVStudio's effects editor opens and saves, so the
effects can be drawn and heard there. This module does what its exporter does,
so `make assets` needs no IDE. Standard library only.
"""

from pathlib import Path

import json
import sys


MAX_TONE, MAX_NOISE, MAX_VOLUME, MAX_PRIORITY = 0xFFF, 0x1F, 15, 15
DEFAULT_PRIORITY = 8  # MSXDEVStudio's default
END = (0xD0, 0x20)  # a noise period of 0x20 cannot exist: it ends a stream


def load(path):
    """The effects, checked, as (name, priority, frames)."""
    doc = json.loads(Path(path).read_text(encoding="utf-8"))
    effects = []
    for n, effect in enumerate(doc["effects"]):
        name = effect["name"]
        where = f"{path}, effect {n} ({name})"
        if not name.isidentifier():
            sys.exit(f"{where}: the name must work as a C name.")
        priority = effect.get("priority", DEFAULT_PRIORITY)
        if not 0 <= priority <= MAX_PRIORITY:
            sys.exit(
                f"{where}: priority {priority} is not between 0 and {MAX_PRIORITY}."
            )
        for i, frame in enumerate(effect["frames"]):
            for key, top in (
                ("tone", MAX_TONE),
                ("noise", MAX_NOISE),
                ("volume", MAX_VOLUME),
            ):
                if not 0 <= frame[key] <= top:
                    value = frame[key]
                    sys.exit(f"{where}, frame {i}: {key} {value} is not in 0 to {top}.")
        effects.append((name, priority, effect["frames"]))
    return effects


def stream(frames):
    """One effect. Tone and noise are written only when they change."""
    out, tone, noise = [], None, None
    for frame in frames:
        control = frame["volume"]
        if not frame["toneOn"]:
            control |= 0x10
        if frame["tone"] != tone:
            control |= 0x20
        if frame["noise"] != noise:
            control |= 0x40
        if not frame["noiseOn"]:
            control |= 0x80
        out.append(control)
        if frame["tone"] != tone:
            tone = frame["tone"]
            out += [tone & 0xFF, tone >> 8]
        if frame["noise"] != noise:
            noise = frame["noise"]
            out.append(noise)
    return out + list(END)


def bank(effects):
    """The count, an offset to each effect, then the effects."""
    streams = [stream(frames) for _, _, frames in effects]
    out = [len(streams) & 0xFF]
    offset = 1 + 2 * len(streams)
    for i, data in enumerate(streams):
        step = offset - (2 + 2 * i)  # the player adds it at the entry's high byte
        out += [step & 0xFF, step >> 8]
        offset += len(data)
    for data in streams:
        out += data
    return bytes(out)
