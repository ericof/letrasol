---
myst:
  html_meta:
    description: "Contribute to LETRASOL: build the ROM, run the checks, change words, artwork or documentation, and send a pull request."
---

# Contribute

LETRASOL is written in C with [MSXgl](https://github.com/aoineko-fr/MSXgl), and its pictures, texts, words and music come from Python tools. Pull requests are welcome at [github.com/ericof/letrasol](https://github.com/ericof/letrasol).

## Build it

On a Mac:

```sh
xcode-select --install
brew install node sdcc openmsx uv
git clone https://github.com/ericof/letrasol
git clone https://github.com/aoineko-fr/MSXgl
cd letrasol
make setup    # once
make run      # build, then play in openMSX
```

[Getting started](getting-started.md) covers Linux, MSXDEVStudio and common problems. `make` lists every command.

## Before a pull request

- `make check` runs the tests and confirms that `gen/` is up to date. `make format` and `make lint` check the Python tools. CI runs them on every pull request, and builds the ROM.
- Play one win and one loss in the language you changed. If you changed start-up or loading, try both C-BIOS and a real MSX2 BIOS: they leave different values in memory.
- Add a news fragment in `news/`: `<issue>.<type>`, or `+<name>.<type>` when there is no issue. The types are in `pyproject.toml`: `feature`, `bugfix`, `internal`, `documentation`, `tests` and `breaking`.

The [roadmap](roadmap.md) lists the next steps, each with the checks that say it is done.

## What to change, and where

| To change | Read |
|---|---|
| The words | [Words](words.md) |
| Pictures, colours, texts, sound effects or music | [Artwork, texts and sound](assets.md) |
| The code | [How it works](architecture.md) and the [memory map](memory-map.md) |
| A choice that is hard to undo | [Decisions](decisions/README.md) |

## The documentation

This site is built with Sphinx and MyST from `docs/`:

```sh
make docs        # build it in docs/_build/html; warnings are errors
make docs-live   # rebuild on each change, at http://127.0.0.1:8050
```

The screenshots and animations come from the game itself. After a change that shows on the screen, run `make screenshots`: it builds the ROM, plays a few rounds in openMSX, and writes the pictures in `docs/_static/screens/`. `make msx1-screenshots` does the same for the MSX1 version, with the BIOS files of a Gradiente Expert DD Plus.

## Releases

Versions are dates, such as `20261228.1`. The maintainer runs `make release`: it writes the version and the changelog, then commits and tags. Pushing the tag publishes the ROM and the MSX1 version's disk on GitHub and updates this site, where each release can be played in WebMSX. The development build follows every change on `main`.
