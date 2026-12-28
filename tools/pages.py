"""Write the index of the site where LETRASOL can be played in WebMSX.

    python tools/pages.py SITE BASE_URL COMMIT

SITE holds main/letrasol.rom, built from COMMIT, and one <version>/letrasol.rom
per release. This copies the newest release to latest/ and writes
SITE/index.html. BASE_URL is where SITE is published.

Standard library only: CI runs it without the project's environment.
"""

from html import escape
from pathlib import Path

import re
import shutil
import sys


ROM = "letrasol.rom"
VERSION = re.compile(r"(\d{8})\.(\d+)")
WEBMSX = "https://webmsx.org/?MACHINE=MSX2&ROM={rom}&CARTRIDGE1_FORMAT=ASCII8"

PAGE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LETRASOL</title>
<style>
:root {{ --bg: #fdf6ec; --ink: #2b2118; --muted: #7a6a5a; --accent: #c2410c; }}
@media (prefers-color-scheme: dark) {{
  :root {{ --bg: #1c1712; --ink: #f3e9dc; --muted: #a8998a; --accent: #fb923c; }}
}}
body {{ margin: 0 auto; max-width: 40rem; padding: 2rem 1rem; background: var(--bg);
  color: var(--ink); font: 1rem/1.5 system-ui, sans-serif; }}
a {{ color: var(--accent); }}
small {{ color: var(--muted); }}
li {{ margin: 0.25rem 0; }}
</style>
</head>
<body>
<h1>LETRASOL</h1>
<p>A five-letter word game for the MSX2, in English, Portuguese and Spanish.
Play it in your browser with WebMSX, or download the ROM for an emulator or a
flash cartridge (512 KB, ASCII-8).</p>
<h2>Releases</h2>
<ul>
{releases}
</ul>
<h2>Development build</h2>
<ul>
{main}
</ul>
<p><small>Source and changes:
<a href="https://github.com/ericof/letrasol">github.com/ericof/letrasol</a></small></p>
</body>
</html>
"""


def versions(site):
    """The release folders in SITE, newest first."""
    found = [p.name for p in site.iterdir() if VERSION.fullmatch(p.name)]
    return sorted(found, key=lambda v: tuple(map(int, v.split("."))), reverse=True)


def entry(label, folder, base):
    rom = f"{base}{folder}/{ROM}"
    return (
        f'<li>{label}: <a href="{escape(WEBMSX.format(rom=rom))}">play in WebMSX</a>'
        f' · <a href="{escape(rom)}">download</a></li>'
    )


def index(site, base, commit):
    """Copy the newest release to latest/, and return the page."""
    found = versions(site)
    releases = []
    if found:
        shutil.copytree(site / found[0], site / "latest", dirs_exist_ok=True)
        releases.append(entry(f"Latest, {found[0]}", "latest", base))
        releases += [entry(v, v, base) for v in found[1:]]
    else:
        releases.append("<li>None yet.</li>")
    main = entry(f"Commit {escape(commit[:7])}", "main", base)
    return PAGE.format(releases="\n".join(releases), main=main)


def main():
    site, base, commit = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
    base = base.rstrip("/") + "/"
    (site / "index.html").write_text(index(site, base, commit), encoding="utf-8")


if __name__ == "__main__":
    main()
