# Decisions

One entry per choice that would be hard to change. Add new ones at the end.

## 1. SCREEN 5 on an ASCII-8 cartridge

SCREEN 5 gives any pixel any of 16 colours, and the VDP can copy blocks quickly. Its pictures are 27 KB each, so a plain 32 KB ROM is not enough. ASCII-8 changes 8 KB at a time, which is exactly 64 lines.

**The cost:** all scenery and interface share 16 colours.

## 2. Pictures are not compressed

There are 192 KB free, and loading is a plain copy. Revisit if the ROM must shrink to 256 KB.

## 3. The rules know nothing about the MSX

`rules.c` and `lexicon.c` compile on any computer, so mistakes in scoring or searching show up in a second instead of in an emulator.

**The cost:** they reach the ROM through `Bank_Read`, which copies three bytes at a time. The search is still instant.

## 4. The keyboard is read through the BIOS

Reading the key matrix directly gives positions, and those differ between Brazilian, European and Japanese machines. The BIOS gives the character.

**The cost:** no key-up events, which this game does not need.

## 5. `gen/` is committed

MSXDEVStudio does not run the Python tools. With `gen/` in Git, opening the project and pressing Build works. `make check` keeps it honest.

## 6. Our own texts instead of MSXgl's `localize`

The fonts are pictures with their own numbering. Converting the texts in Python also lets us check that each one fits before building.

## 7. Versions are dates

A version is the day of the release and its number that day: `20261228.1`, then `20261228.2` if a second one follows. A game has no API to break, so the date says what a player wants to know: how recent their copy is.

The version is kept in `version.txt`. Between releases it holds the last one; before the first, `20261228.0`. `tools/build_assets.py` refuses anything that is not a real date followed by a number, and writes it on the About page wherever `data/text.toml` says `{version}`.

`make release` runs [repoplone](https://github.com/plone/repoplone) with the steps in `repository.toml`: it shows the changelog, picks the next version, writes `CHANGELOG.md` and `version.txt`, runs `make assets`, then commits and tags. `make release ARGS=--dry-run` shows the same without writing. Pushing the tag starts `.github/workflows/release.yml`, which runs CI, builds the ROM and publishes it as a GitHub release, with the changelog entry as its notes. The file is always `letrasol.rom`, so the README can link to `releases/latest/download/letrasol.rom`.

The GitHub Pages site is this documentation, with every released ROM and the build of the latest commit on main beside it, each with a link that opens it in WebMSX. webmsx.org downloads a ROM through its own server, so it needs a public address: a release download works, but CI's artifacts need a login. `tools/pages.py` writes the list of releases into the documentation, and `.github/workflows/pages.yml` builds and deploys the site after each push to main and each release. Pull requests are not deployed: download the ROM from the CI run instead.

**The cost:** repoplone 2 is still in alpha, so the Makefile pins its version.
