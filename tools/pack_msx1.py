"""Put together the disk of the MSX1 version.

    python tools/pack_msx1.py msx1/out/loader.ihx msx1/out/letrasol.com DISK IMAGE

DISK is a folder, which openMSX can use as a disk. IMAGE is the same as a 720 KB
disk image. The disk starts Disk BASIC, which every MSX with a disk drive has:
AUTOEXEC.BAS loads LETRASOL.BIN, and nothing on the disk belongs to anybody else.

Standard library only.
"""

from pathlib import Path

import shutil
import struct
import sys


ROOT = Path(__file__).resolve().parent.parent
FILES = ROOT / "msx1/gen/disk"
AUTOEXEC = ROOT / "msx1/boot/autoexec.bas"

# As in msx1/boot/loader.asm.
IMAGE = 0x8800
KERNEL_AT = 0x8980
GAME_AT = 0x8B00
KERNEL = 0xD800
SIZE_AT = 2  # where the loader wants the size of the game

# An empty file of scores: the game starts from 0, and writing over a file is much
# faster than making one. The size of File in msx1/src/scores.c.
SCORES = {"LETRASOL.SCO": bytes(59)}

SECTOR = 512
SECTORS = 1440
CLUSTER = 2  # sectors
FATS = 2
FAT_SECTORS = 3
ENTRIES = 112
MEDIA = 0xF9  # 720 KB
DATA = 1 + FATS * FAT_SECTORS + ENTRIES * 32 // SECTOR  # its first sector
CLUSTERS = (SECTORS - DATA) // CLUSTER


def read_hex(text):
    """The bytes of an Intel HEX file, as {address: byte}."""
    memory = {}
    for line in text.split():
        record = bytes.fromhex(line.removeprefix(":"))
        count, at, kind = record[0], int.from_bytes(record[1:3], "big"), record[3]
        if sum(record) & 0xFF:
            sys.exit(f"Bad checksum in the loader: {line}")
        if kind == 0:
            memory |= {at + n: byte for n, byte in enumerate(record[4 : 4 + count])}
    return memory


def part(memory, start, room):
    """The bytes from `start`, with zeros up to `room`."""
    end = start + room
    return bytes(memory.get(at, 0) for at in range(start, end))


def program(loader, game):
    """LETRASOL.BIN: a file for BLOAD, with the loader, its kernel and the game."""
    memory = read_hex(loader)
    head, kernel = KERNEL_AT - IMAGE, GAME_AT - KERNEL_AT
    outside = [
        at
        for at in memory
        if not (IMAGE <= at < KERNEL_AT or KERNEL <= at < KERNEL + kernel)
    ]
    if outside:
        sys.exit(f"The loader is too big: it has a byte at {min(outside):04X}h.")
    if GAME_AT + len(game) > KERNEL:
        sys.exit(f"The game takes {len(game)} bytes: too many to load at once.")
    data = bytearray(part(memory, IMAGE, head) + part(memory, KERNEL, kernel) + game)
    struct.pack_into("<H", data, SIZE_AT, len(game))
    return struct.pack("<BHHH", 0xFE, IMAGE, IMAGE + len(data) - 1, IMAGE) + data


def basic(text):
    """A BASIC program as text, the way SAVE with ,A leaves it."""
    return "\r\n".join([*text.splitlines(), "\x1a"]).encode("ascii")


def contents(loader, game):
    """Every file of the disk, in order."""
    files = {
        "AUTOEXEC.BAS": basic(AUTOEXEC.read_text(encoding="ascii")),
        "LETRASOL.BIN": program(loader, game),
    }
    for path in sorted(FILES.iterdir()):
        files[path.name] = path.read_bytes()
    return files | SCORES


def boot_sector():
    sector = bytearray(SECTOR)
    sector[:11] = b"\xeb\xfe\x90LETRASOL"
    fields = (SECTOR, CLUSTER, 1, FATS, ENTRIES, SECTORS, MEDIA, FAT_SECTORS, 9, 2, 0)
    struct.pack_into("<HBHBHHBHHHH", sector, 11, *fields)
    sector[0x1E] = 0xC9  # the disk's ROM calls this: return, and start BASIC
    return bytes(sector)


def disk_image(files):
    """A 720 KB disk with these files, each in one piece."""
    fat = [0xF00 | MEDIA, 0xFFF]
    directory, data = b"", b""
    for name, content in files.items():
        size = CLUSTER * SECTOR
        count = -(-len(content) // size)
        first = len(fat)
        fat += [*range(first + 1, first + count), 0xFFF]
        stem, _, extension = name.partition(".")
        date = (2026 - 1980) << 9 | 1 << 5 | 1  # always the same, so the image is too
        directory += f"{stem:<8}{extension:<3}".encode("ascii") + struct.pack(
            "<B10xHHHI", 0, 0, date, first, len(content)
        )
        data += content.ljust(count * size, b"\0")
    if len(fat) - 2 > CLUSTERS or len(files) > ENTRIES:
        sys.exit("The files do not fit on a 720 KB disk.")
    if len(fat) % 2:
        fat.append(0)
    packed = b"".join(
        (low | high << 12).to_bytes(3, "little")
        for low, high in zip(fat[::2], fat[1::2], strict=True)
    ).ljust(FAT_SECTORS * SECTOR, b"\0")
    image = boot_sector() + packed * FATS + directory.ljust(ENTRIES * 32, b"\0") + data
    return image.ljust(SECTORS * SECTOR, b"\0")


def main():
    loader, game, folder, image = map(Path, sys.argv[1:])
    files = contents(loader.read_text(), game.read_bytes())
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    for name, content in files.items():
        (folder / name).write_bytes(content)
    image.write_bytes(disk_image(files))


if __name__ == "__main__":
    main()
