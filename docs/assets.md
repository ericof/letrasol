# Artwork, texts and sound

Everything in `gen/` is made by `make assets` from these sources:

| To change | Edit | Then |
|---|---|---|
| Pictures, tiles, fonts, colours | `tools/art.py` | `make assets` and `make design` |
| Messages | `data/text.toml` | `make assets` |
| Words | `data/words/` | `make assets` (see [Words](words.md)) |
| Sound effects | `data/effects.sfx.json` | `make assets` |
| Music | `data/music.toml` | `make assets` |
| Pictures of the MSX1 version | `tools/art_msx1.py` | `make assets` and `make design` |

The files of the [MSX1 version](msx1-plan.md)'s disk are in `msx1/gen/disk/`, and its fonts, tables and texts in `msx1/gen/`. The same command makes them, with `tools/build_msx1.py`. It uses the same words and the same fonts, so a change to `tools/art.py` or `data/words/` can change both folders.

Commit `gen/` and `msx1/gen/` with the change. MSXDEVStudio builds from it directly, and `make check` fails if one is out of date.

## Pictures

`tools/art.py` draws every pixel in code, on a canvas of palette numbers. It needs only standard Python. `make design` uses the same code to redraw the mock-ups in `docs/design/`.

To use a picture drawn elsewhere, convert it to 27,136 bytes: 212 lines of 128 bytes, two pixels per byte, left pixel in the high half. Then return those bytes for `title.bin` or `game.bin` in `build()` in `tools/build_assets.py`. It must use this project's palette.

## Texts

Use capitals. The tool checks two things and tells you what to fix:

- **Length.** Each message has a limit, listed in `LIMITS` in `tools/build_assets.py`.
- **Letters.** A new accent needs an entry in `ACCENTS` in `tools/art.py` and in `CHARSET` in `tools/build_assets.py`.

`won` and `lost` use the big font, which has only A to Z, Ñ, `!` and `¡`.

`[title]` has the lines for the bottom of the title: `msx2` for the MSX2 version, up to 40 characters each, and `msx1` for the MSX1 version, up to 26. The title shows another line each time, in the order of the list. A cartridge remembers nothing when the power goes off, so the first line depends on the seconds of the MSX2's clock. The mock-ups show the first line of each list.

The `[about]` section is in English only: the music button's ON and OFF, and the lines of the About page. A line holds 38 characters. `# ` makes a heading, and `[green] `, `[yellow] ` or `[grey] ` puts a square of that colour before the line, which leaves room for 35.

## Sound effects

`data/effects.sfx.json` is a file of MSXDEVStudio's effects editor: open it there to hear an effect and draw its pitch, noise and volume frame by frame. Its `export` is empty on purpose, so the IDE writes no C of its own. `tools/sfx.py` packs it as an ayFX bank, the same bytes MSXDEVStudio would.

An effect's place in the file is its number (`SFX_KEY` and the others, in `gen/sfx.h`), so add new ones at the end. Priority 0 matters most: an effect only cuts off one that matters as much or less. Effects play on channel C, over the music.

## Music

`data/music.toml` holds the pieces, played in order and looped. Each has a melody, played as a violin on channel A, and a bass, played as a piano on channel B. A note is its name, octave and length in sixteenths: `g#5:2`, `bb3:4`, or `r:4` for a rest. A piece is made of sections, `[piece.A]`, `[piece.B]` and so on, and `form = "AABA"` gives the order they play in. In each section both voices must last the same, and the tool says so if they do not. `speed` is frames per sixteenth at 60 Hz; on a 50 Hz machine the player keeps the same tempo.

The instruments are the volume tables at the top of `src/music.c`.

## Adding a language

1. Add a section to `data/text.toml` and a folder in `data/words/`.
2. Add its code to `LANGS` in `tools/build_assets.py`.
3. Give its word file a segment in `letrasol.msxproj` and `project_config.js`.
4. Make room in the menu: `title_screen` in `tools/art.py`, `DrawMenuLine` in `src/screens.c`.
5. If its keyboard differs, add a row in `src/board.c`, as Spanish does for Ñ.
