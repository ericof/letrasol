"""Take the documentation's screenshots and animations in openMSX.

    python tools/screenshots.py OPENMSX out/letrasol.map emul/rom/letrasol.rom
    python tools/screenshots.py OPENMSX msx1/out/letrasol.map msx1/emul/letrasol.dsk

Plays the ROM with tools/screenshots.tcl, then writes docs/_static/screens/:
the still pictures as PNG, title.gif and round.gif from the frames taken
during the logo animation and an English round, and the logo and the L tile
cut from the title, for the site's logo and icon. With the disk, it writes the
still pictures of the MSX1 version, msx1-*.png. Run it through
`make screenshots` or `make msx1-screenshots`, after any change that shows on
the screen.
"""

from pathlib import Path
from PIL import Image

import art
import os
import re
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/_static/screens"
MACHINE = "C-BIOS_MSX2"
STILLS = ("title", "about", "game", "win", "lose", "game-es")
# C-BIOS cannot read disks, so this one needs the BIOS files of the machine.
MSX1_MACHINE = "Gradiente_Expert_DD_Plus"
MSX1_STILLS = ("msx1-title", "msx1-game", "msx1-win", "msx1-lose")
# Frames per second, as tools/screenshots.tcl takes them.
ANIMATIONS = {"title": 10, "round": 8}
# The round ends on the win screen, which stays a while before it starts again.
HOLD_MS = 2500
# The MSX screen in a raw screenshot, without the border around it.
SCREEN = (32, 14, 32 + 256, 14 + 212)
MSX1_SCREEN = (32, 24, 32 + 256, 24 + 192)


def logo_boxes():
    """The whole logo and its first tile, as (left, top, right, bottom) boxes."""
    shadow, margin = 3, 3

    def right_of(word, x):
        return x + (len(word) - 1) * art.LOGO_PITCH + art.LOGO_W + shadow

    (_, x, y), (_, _, last_y) = art.LOGO
    left, top = x - margin, y - margin
    right = max(right_of(word, wx) for word, wx, _ in art.LOGO) + margin
    bottom = last_y + art.LOGO_H + shadow + margin
    # The next tile starts close to the first one: no margin on that side.
    tile = (left, top, x + art.LOGO_W + shadow, bottom - (last_y - y))
    return (left, top, right, bottom), tile


def square(image):
    """The image in the middle of a transparent square."""
    side = max(image.size)
    out = Image.new("RGBA", (side, side))
    out.paste(image, ((side - image.width) // 2, (side - image.height) // 2))
    return out


def symbol(map_text, name):
    """The address of a public symbol in SDCC's map, as 0x hex."""
    match = re.search(rf"^\s+([0-9A-F]{{8}})\s+{re.escape(name)}\s", map_text, re.M)
    if not match:
        sys.exit(f"{name} is not in the map. Run `make build` first.")
    return f"0x{int(match[1], 16):04X}"


def screen(path, box=SCREEN):
    """A raw screenshot, cut to the MSX screen."""
    return Image.open(path).convert("RGB").crop(box)


def animation(frames, fps, hold_last):
    """Frames as (images, durations in ms): runs of equal frames are merged."""
    images, durations = [], []
    for path in frames:
        image = screen(path)
        if images and image.tobytes() == images[-1].tobytes():
            durations[-1] += 1000 // fps
            continue
        images.append(image)
        durations.append(1000 // fps)
    if hold_last:
        durations[-1] = max(durations[-1], HOLD_MS)
    return images, durations


def save_gif(path, images, durations):
    palette = [
        image.quantize(colors=16, method=Image.Quantize.MEDIANCUT) for image in images
    ]
    palette[0].save(
        path,
        save_all=True,
        append_images=palette[1:],
        duration=durations,
        loop=0,
        optimize=True,
        disposal=1,
    )


def play(openmsx, media, env):
    """Run tools/screenshots.tcl in openMSX, with a machine and a cartridge or disk."""
    subprocess.run(
        [openmsx, *media, "-script", str(ROOT / "tools/screenshots.tcl")],
        env=os.environ | env,
        check=True,
        stdout=subprocess.DEVNULL,
    )


def take_msx1(openmsx, map_path, disk):
    address = symbol(map_path.read_text(), "_Lexicon_GetAnswer")
    # The ROMs share the program's addresses: its first bytes tell them apart.
    # A .com file starts at 0100h.
    start = int(address, 16) - 0x100
    code = map_path.with_suffix(".com").read_bytes()[start : start + 6]
    with tempfile.TemporaryDirectory() as folder:
        # The game saves its scores: not on the disk that was built.
        copy = shutil.copy(disk, folder)
        env = {
            "LETRASOL_VERSION": "msx1",
            "LETRASOL_SHOTS": folder,
            "LETRASOL_ANSWER_BP": address,
            "LETRASOL_ANSWER_CODE": code.hex(),
        }
        play(openmsx, ["-machine", MSX1_MACHINE, "-diska", str(copy)], env)
        for name in MSX1_STILLS:
            image = screen(Path(folder) / f"{name}.png", MSX1_SCREEN)
            image.save(OUT / f"{name}.png", optimize=True)


def take_msx2(openmsx, map_path, rom):
    breakpoint_at = symbol(map_path.read_text(), "_Lexicon_GetAnswer")
    with tempfile.TemporaryDirectory() as shots:
        env = {
            "LETRASOL_VERSION": "msx2",
            "LETRASOL_SHOTS": shots,
            "LETRASOL_ANSWER_BP": breakpoint_at,
        }
        media = ["-machine", MACHINE, "-carta", str(rom), "-romtype", "ascii8"]
        play(openmsx, media, env)
        shots = Path(shots)
        for name in STILLS:
            screen(shots / f"{name}.png").save(OUT / f"{name}.png", optimize=True)
        title = Image.open(OUT / "title.png")
        logo, icon = logo_boxes()
        title.crop(logo).save(OUT / "logo.png", optimize=True)
        square(title.crop(icon)).save(OUT / "icon.png", optimize=True)
        for name, fps in ANIMATIONS.items():
            frames = sorted(shots.glob(f"{name}-*.png"))
            images, durations = animation(frames, fps, hold_last=name == "round")
            save_gif(OUT / f"{name}.gif", images, durations)


def main():
    openmsx, map_path, game = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
    OUT.mkdir(parents=True, exist_ok=True)
    take = take_msx1 if game.suffix == ".dsk" else take_msx2
    take(openmsx, map_path, game)
    for path in sorted(OUT.iterdir()):
        print(f"{path.relative_to(ROOT)}: {path.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
