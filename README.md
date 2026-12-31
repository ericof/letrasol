# LETRASOL

A five-letter word game for the MSX2, in English, Portuguese and Spanish. You have six guesses. Win and the sun shines; lose and night falls.

![A round of LETRASOL: four guesses, then the win screen](docs/_static/screens/round.gif)

It runs in SCREEN 5 from a 512 KB ASCII-8 cartridge, and is written in C with [MSXgl](https://github.com/aoineko-fr/MSXgl).

## Quick start

- **Play in your browser:** [LETRASOL in WebMSX](https://webmsx.org/?MACHINE=MSX2&ROM=https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8).
- **Download the ROM:** [letrasol.rom](https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom), the latest release. It runs in any MSX2 emulator, or on a real MSX2 from a flash cartridge. In openMSX:

  ```sh
  openmsx -machine C-BIOS_MSX2 -carta letrasol.rom -romtype ascii8
  ```

**[The LETRASOL site](https://ericof.github.io/letrasol/)** has how to install and play, [every release](https://ericof.github.io/letrasol/play/releases.html) and the build of the latest change, ready to play or download. The [changelog](CHANGELOG.md) says what changed.

## Controls

| Key | Action |
|---|---|
| Up, Down, 1 to 3 | Choose a language |
| Arrows, then Enter | On the title, also reach the F1 and F2 buttons |
| A to Z, Ñ | Type a letter |
| Enter | Accept |
| Backspace | Delete a letter |
| Esc | Back to the title |
| F1 | Music on or off |
| F2 | How to play and credits, from the title |

## Status

You can play full rounds in all three languages. Joystick, saved scores and flipping the board's tiles are still to do: see the [roadmap](docs/roadmap.md).

A version for the MSX1 is being made. It plays full rounds in the three languages, and you have to build it yourself for now: see [Getting started](docs/getting-started.md#the-msx1-version) and [its plan](docs/msx1-plan.md).

The word lists are short starter lists, and the game accepts any five letters as a guess until you add a full list. See [Words](docs/words.md).

## Contributing

You need Node.js, SDCC, openMSX and [uv](https://docs.astral.sh/uv/), which brings Python. On a Mac:

```sh
xcode-select --install
brew install node sdcc openmsx uv
git clone https://github.com/ericof/letrasol
git clone https://github.com/aoineko-fr/MSXgl
cd letrasol
make setup    # once
make run      # build, then play in openMSX
```

[Getting started](docs/getting-started.md) covers Linux, MSXDEVStudio and common problems.

- `make check` runs the tests, and `make format` and `make lint` check the Python tools. CI runs them on every pull request, and builds the ROM.
- Every pull request needs a news fragment in `news/`: `<issue>.<type>`, or `+<name>.<type>` without an issue. The types are in `pyproject.toml`.
- The [roadmap](docs/roadmap.md) lists the next steps, each with the checks that say it is done.

Versions are dates, such as `20261228.1`. `make release` writes the version, the changelog, a commit and a tag; pushing the tag publishes the ROM. See [Decisions](docs/decisions/README.md#7-versions-are-dates).

## Documentation

The documentation is published at **[ericof.github.io/letrasol](https://ericof.github.io/letrasol/)**, built with Sphinx from `docs/`: `make docs` builds it, `make docs-live` rebuilds it as you write. Its pages:

- [Install and run](docs/play/install.md) and [How to play](docs/play/how-to-play.md)
- [Game design](docs/game-design.md): the screens, the palette and the music
- [Getting started](docs/getting-started.md): install, build, run, fix problems
- [Architecture](docs/architecture.md): what each file does and how a round flows
- [Memory map](docs/memory-map.md): ROM segments, RAM and video memory
- [Artwork and texts](docs/assets.md): change the pictures, colours or messages
- [Words](docs/words.md): add words or a full dictionary
- [Roadmap](docs/roadmap.md): the next steps, each with its checks
- [Decisions](docs/decisions/README.md): why things are the way they are

## Credits and licences

Made with [MSXDEVStudio](https://github.com/GaragusoPD/MSXDEVStudio), whose licence asks for this credit.

MSXgl is by Guillaume "Aoineko" Blanchard, under CC BY-SA 4.0.

The music is short themes from Antonio Vivaldi's *The Four Seasons* (1725), in the public domain, arranged for the MSX's sound chip.

This project has no licence of its own yet. Choose one before publishing, and check what MSXgl's ShareAlike terms mean for the ROM.
