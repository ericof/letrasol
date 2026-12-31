"""Check a finished build of the MSX1 version.

    python tools/check_msx1.py msx1/out/letrasol.map msx1/emul/disk

1. The program and its variables must keep to the memory budget of
   docs/msx1-plan.md. The words have their own check, in build_msx1.py.
2. Every file of msx1/gen/disk/ must be on the disk, unchanged.
3. The files must fit on a 360 KB disk.
"""

from pathlib import Path

import re
import sys


ROOT = Path(__file__).resolve().parent.parent
START = 0x0100
PROGRAM_LIMIT = 0xD800 - 0x8B00  # what the loader can take: see msx1/boot/loader.asm
VARIABLES_LIMIT = 0x5400 - START - PROGRAM_LIMIT  # the stack has its own place
DISK_LIMIT = 340 * 1024


def check(map_text, disk):
    """What is wrong with the build, and a line that sums it up."""
    at = {
        name: int(value, 16)
        for value, name in re.findall(r"^\s+([0-9A-F]{8})\s+(\w+)", map_text, re.M)
    }
    program = at["s__DATA"] - START
    variables = at["s__HEAP"] - at["s__DATA"]
    problems = [
        f"The {name} takes {size} bytes, and the budget is {limit}."
        for name, size, limit in (
            ("program", program, PROGRAM_LIMIT),
            ("space for variables", variables, VARIABLES_LIMIT),
        )
        if size > limit
    ]
    files = {path.name.upper(): path for path in disk.iterdir()}
    for source in sorted((ROOT / "msx1/gen/disk").iterdir()):
        copy = files.get(source.name)
        if copy is None or copy.read_bytes() != source.read_bytes():
            problems.append(f"{source.name} is missing from the disk, or different.")
    problems += [
        f"{name} is missing from the disk."
        for name in ("AUTOEXEC.BAS", "LETRASOL.BIN")
        if name not in files
    ]
    total = sum(path.stat().st_size for path in files.values())
    if total > DISK_LIMIT:
        problems.append(f"The files take {total} bytes, and the limit is {DISK_LIMIT}.")
    summary = (
        f"Program: {program / 1024:.1f} of {PROGRAM_LIMIT / 1024:.4g} KB. "
        f"Variables: {variables} of {VARIABLES_LIMIT} bytes. "
        f"Disk: {total / 1024:.0f} of {DISK_LIMIT // 1024} KB, {disk}"
    )
    return problems, summary


def main():
    problems, summary = check(Path(sys.argv[1]).read_text(), Path(sys.argv[2]))
    print(summary)
    if problems:
        sys.exit("\n".join(problems))


if __name__ == "__main__":
    main()
