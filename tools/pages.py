"""Write the parts of the documentation that only the deploy knows.

    python tools/pages.py SITE BASE_URL COMMIT

SITE holds main/, built from COMMIT, and one folder per release, named after its
version. Each has letrasol.rom, the MSX2 version, and letrasol.dsk, the MSX1
version, which the first releases do not have. This copies the newest of each to
latest/, then writes docs/_generated/releases.md, the table of releases, and
docs/_generated/development.md, the commit of the development build. BASE_URL
is where SITE is published. The documentation is built after this, into SITE.

Standard library only.
"""

from pathlib import Path

import re
import shutil
import sys


ROOT = Path(__file__).resolve().parent.parent
GENERATED = ROOT / "docs/_generated"
REPOSITORY = "https://github.com/ericof/letrasol"
ROM = "letrasol.rom"
DISK = "letrasol.dsk"
VERSION = re.compile(r"(\d{8})\.(\d+)")
WEBMSX = {
    ROM: "https://webmsx.org/?MACHINE=MSX2&ROM={url}&CARTRIDGE1_FORMAT=ASCII8",
    DISK: "https://webmsx.org/?MACHINE=MSX1A&DISK={url}",
}


def versions(site):
    """The release folders in SITE, newest first."""
    found = [p.name for p in site.iterdir() if VERSION.fullmatch(p.name)]
    return sorted(found, key=lambda v: tuple(map(int, v.split("."))), reverse=True)


def links(site, folder, base, name):
    """The links to play and download a file, or a note without it."""
    if not (site / folder / name).exists():
        return "Not in this one"
    url = f"{base}{folder}/{name}"
    return f"[Play]({WEBMSX[name].format(url=url)}) or [download]({url})"


def copy_latest(site):
    """Copy the newest file of each version of the game to latest/.

    Until a release has the disk, the one of the development build takes its
    place: the documentation links to it, and must find something there.
    """
    for name, folders in (
        (ROM, versions(site)),
        (DISK, [*versions(site), "main"]),
    ):
        source = next(
            (site / f / name for f in folders if (site / f / name).exists()), None
        )
        if source:
            (site / "latest").mkdir(exist_ok=True)
            shutil.copy(source, site / "latest" / name)


def releases(site, base):
    """The table of releases."""
    found = versions(site)
    if not found:
        return "No release yet.\n"
    rows = ["| Version | MSX2 | MSX1 | |", "|---|---|---|---|"]
    for n, version in enumerate(found):
        name = f"**{version}** (latest)" if n == 0 else version
        rom, disk = (links(site, version, base, file) for file in (ROM, DISK))
        notes = f"[What changed]({REPOSITORY}/releases/tag/{version})"
        rows.append(f"| {name} | {rom} | {disk} | {notes} |")
    return "\n".join(rows) + "\n"


def development(commit):
    short = commit[:7]
    return f"Built from commit [`{short}`]({REPOSITORY}/commit/{commit}).\n"


def main():
    site, base, commit = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
    base = base.rstrip("/") + "/"
    copy_latest(site)
    GENERATED.mkdir(exist_ok=True)
    (GENERATED / "releases.md").write_text(releases(site, base), encoding="utf-8")
    (GENERATED / "development.md").write_text(development(commit), encoding="utf-8")


if __name__ == "__main__":
    main()
