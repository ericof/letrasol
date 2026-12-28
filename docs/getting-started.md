# Getting started

## 1. Install the tools

**macOS**

```sh
xcode-select --install
brew install node sdcc openmsx uv
```

**Linux**: install Node.js, g++, make, openMSX and [uv](https://docs.astral.sh/uv/) with your package manager. MSXgl brings its own SDCC.

`uv` creates a virtual environment in `.venv` with everything the Python tools need, and downloads Python 3.14 or later if you do not have it. `make setup` does this for you; `make install` does only this part.

## 2. Get MSXgl

```sh
git clone https://github.com/aoineko-fr/MSXgl ../MSXgl
make setup
```

`make setup` compiles one MSXgl tool and writes a small `node` wrapper in `~/.msxgl-tools`. Run it again if you move MSXgl or update SDCC. The project was last built with MSXgl commit `2a9fffb`.

If MSXgl is somewhere else, create `local.mk`:

```make
MSXGL = $(HOME)/src/MSXgl
```

## 3. Build and play

```sh
make run      # build, then open openMSX
make check    # run the tests
make format   # format the Python code
make lint     # check the Python code
make          # list every command
```

The ROM is `emul/rom/letrasol.rom`. `make run` uses the free C-BIOS machine. To use a real MSX2 whose BIOS files you have:

```sh
make run MACHINE=Philips_NMS_8250
```

## Using MSXDEVStudio

Open `letrasol.msxproj`. On a Mac, or on Linux with MSXgl from Git, set **Toolchain Settings > Node override** to `~/.msxgl-tools/node`, written out as a full path.

The IDE writes `project_config.js` from `letrasol.msxproj` before each build. Edit the `.msxproj` or the IDE's settings, not `project_config.js`. Both are committed because `make` reads the second one.

The IDE does not run `make assets`. Run it yourself after changing artwork, texts or words.

## When something goes wrong

| What you see | What to do |
|---|---|
| `MSXgl not found` | Set `MSXGL` in `local.mk` |
| `uv not found` | Install [uv](https://docs.astral.sh/uv/) |
| `Run 'make setup' first` | Do that |
| `... is missing from the ROM` | MSXgl used an old MSXhex. Run `make setup` |
| `Out of date: gen/...` | Run `make assets` and commit the result |
| `The program has grown into bank 3` | See [Memory map](memory-map.md) |
| Works in one emulator, not in another | Look for a static variable that is never set: see [Architecture](architecture.md#rules-to-keep) |
