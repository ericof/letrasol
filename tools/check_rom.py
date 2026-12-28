"""Check a finished build.

    python tools/check_rom.py out/letrasol.map emul/rom/letrasol.rom

1. The program must stay below A000h. Bank 3 (A000h-BFFFh) is where the game maps
   pictures and word lists: mapping a segment would replace running code.
2. Every file in letrasol.msxproj must really be in the ROM. MSXgl can report
   success without them when its MSXhex tool is out of date.
"""

from pathlib import Path

import json
import re
import sys


ROOT = Path(__file__).resolve().parent.parent
START, WINDOW = 0x4000, 0xA000

map_path, rom_path = map(Path, sys.argv[1:3])
end = START

# SDCC's map gives each area as "l__NAME" (length) and "s__NAME" (start).
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"^\s+([0-9A-F]{8})\s+([ls]__\w+)", map_path.read_text(), re.M
    )
}
for name, start in symbols.items():
    if name.startswith("s__") and START <= start < 0xC000:
        end = max(end, start + symbols.get("l" + name[1:], 0))

rom = rom_path.read_bytes()
project = json.loads((ROOT / "letrasol.msxproj").read_text(encoding="utf-8"))
for entry in project["files"]["rawFiles"]:
    data, at = (ROOT / entry["file"]).read_bytes(), entry["segment"] * 8192
    if rom[at : at + len(data)] != data:
        sys.exit(
            f"{entry['file']} is missing from the ROM. "
            "Run `make setup` to rebuild MSXhex."
        )

used, room = end - START, WINDOW - START
print(
    f"Program: {used / 1024:.1f} of {room // 1024} KB. "
    f"ROM: {len(rom) // 1024} KB, {rom_path}"
)
if end > WINDOW:
    sys.exit("The program has grown into bank 3 (A000h). See docs/memory-map.md.")
