# LETRASOL

A word game for the MSX2 in C (SDCC, MSXgl), with Python tools for the data.

## Commands

- `make check`: tests. Run after every change
- `make format` and `make lint`: ruff on `tools/` and `tests/`. Run both after editing Python
- `make build`: build the ROM and check its contents
- `make run`: play it in openMSX
- `make msx1-build` and `make msx1-run`: the same for the MSX1 version, in `msx1/`. It needs a machine with a disk drive, not C-BIOS
- `make assets`: after editing `tools/art.py`, `tools/art_msx1.py`, `data/` or `files.rawFiles` in `letrasol.msxproj`
- `make docs`: build the documentation site with Sphinx; warnings are errors. `make docs-live` rebuilds it while you write
- `make screenshots`: after a change that shows on the screen, retake the pictures in `docs/_static/screens/` in openMSX. `make msx1-screenshots` for the MSX1 version
- `make release`: Érico's to run. It sets `version.txt`, runs `make assets`, builds the changelog, commits and tags. Pushing the tag publishes the ROM

## Rules

- Never edit `gen/` or `msx1/gen/`. Change its source, run `make assets`, commit both.
- Settings go in `letrasol.msxproj`. Make the same change in `project_config.js`: a test compares them.
- Set every static variable in an `Initialize` function, even to zero. RAM is not cleared at power-on.
- `u8` counters wrap at 256. Count down, or use `u16`, when a loop goes near 255.
- `src/rules.c`, `src/lexicon.c` and `msx1/src/lexicon.c` must stay free of MSX code. New logic there needs a test.
- The program must end below A000h. Put large data in a ROM segment.
- Check MSXgl's headers in `$(MSXGL)/engine/src` before using a function. Do not guess names.
- MSXgl can print errors and still exit with 0. Read its output; `tools/check_rom.py` catches missing files.

## Checking a change

1. `make check` and `make build` pass.
2. In openMSX, play one win and one loss in the language you touched.
3. If you touched start-up or loading, test on C-BIOS and on a real MSX2 BIOS. They leave different values in RAM.

Every pull request needs a news fragment in `news/`: `<issue>.<type>`, or `+<name>.<type>` without an issue. The types are in `pyproject.toml`.

Next steps and their acceptance checks are in `docs/roadmap.md`. Do one step at a time, and respect its "Not now" list. The MSX1 version has its own plan, `docs/msx1-plan.md`.
