"""Write the parts of the documentation that only the deploy knows.

    python tools/pages.py SITE BASE_URL COMMIT

SITE holds main/letrasol.rom, built from COMMIT, and one <version>/letrasol.rom
per release. This copies the newest release to latest/, then writes
docs/_generated/releases.md, the table of releases, and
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
VERSION = re.compile(r"(\d{8})\.(\d+)")
WEBMSX = "https://webmsx.org/?MACHINE=MSX2&ROM={rom}&CARTRIDGE1_FORMAT=ASCII8"


def versions(site):
    """The release folders in SITE, newest first."""
    found = [p.name for p in site.iterdir() if VERSION.fullmatch(p.name)]
    return sorted(found, key=lambda v: tuple(map(int, v.split("."))), reverse=True)


def links(folder, base):
    rom = f"{base}{folder}/{ROM}"
    return f"[Play in WebMSX]({WEBMSX.format(rom=rom)})", f"[Download]({rom})"


def releases(site, base):
    """Copy the newest release to latest/, and return the table of releases."""
    found = versions(site)
    if not found:
        return "No release yet.\n"
    shutil.copytree(site / found[0], site / "latest", dirs_exist_ok=True)
    rows = ["| Version | | | |", "|---|---|---|---|"]
    for n, version in enumerate(found):
        name = f"**{version}** (latest)" if n == 0 else version
        play, download = links(version, base)
        notes = f"[What changed]({REPOSITORY}/releases/tag/{version})"
        rows.append(f"| {name} | {play} | {download} | {notes} |")
    return "\n".join(rows) + "\n"


def development(commit):
    short = commit[:7]
    return f"Built from commit [`{short}`]({REPOSITORY}/commit/{commit}).\n"


def main():
    site, base, commit = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
    base = base.rstrip("/") + "/"
    GENERATED.mkdir(exist_ok=True)
    (GENERATED / "releases.md").write_text(releases(site, base), encoding="utf-8")
    (GENERATED / "development.md").write_text(development(commit), encoding="utf-8")


if __name__ == "__main__":
    main()
