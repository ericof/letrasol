---
myst:
  html_meta:
    description: "LETRASOL, a five-letter word game for the MSX2 and the MSX1, in English, Portuguese and Spanish. Play it in your browser or download it."
---

# LETRASOL

:::::{div} ls-hero

::::{div}

**Guess the hidden word in six tries.**
A five-letter word game for the MSX2 and the MSX1, in English, Portuguese and Spanish.
Win and the sun shines; lose and night falls.

**MSX2**: a cartridge, with the richest picture

```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play in your browser
```

```{button-link} https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom
:color: light
:shadow:

{octicon}`download;1.1em;sd-mr-1` Download the ROM
```

**MSX1**: a disk, for 64 KB and a disk drive

```{button-link} https://webmsx.org/?MACHINE=MSX1A&DISK=https://ericof.github.io/letrasol/latest/letrasol.dsk
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play in your browser
```

```{button-link} https://ericof.github.io/letrasol/latest/letrasol.dsk
:color: light
:shadow:

{octicon}`download;1.1em;sd-mr-1` Download the disk
```

:::{div} ls-small
Not sure? In the browser, any computer runs both: start with the MSX2 version. [Which version?](play/install.md#which-version) has the details, and [Releases](play/releases.md) the older ones and the development build.
:::

::::

```{image} _static/screens/title.gif
:alt: The LETRASOL title screen: the letters of the logo flip to green, the sun glows, night falls and day comes back.
```

:::::

## Play

::::{grid} 1 2 3 3
:gutter: 3

:::{grid-item-card} Install and run
:link: play/install
:link-type: doc
:img-top: _static/screens/title.png
:img-alt: The title screen, with the three languages.

In the browser, in an emulator, or on a real MSX2 or MSX1.
:::

:::{grid-item-card} How to play
:link: play/how-to-play
:link-type: doc
:img-top: _static/screens/game.png
:img-alt: A round in progress, with green and yellow tiles.

The rules, the colours of the tiles, and the keys.
:::

:::{grid-item-card} Releases
:link: play/releases
:link-type: doc
:img-top: _static/screens/win.png
:img-alt: A won round, with the statistics.

Every version, the development build, and what changed.
:::

::::

## Behind the game

::::{grid} 1 2 3 3
:gutter: 3

:::{grid-item-card} Game design
:link: game-design
:link-type: doc

The screens, the sunset palette, the music, and the choices behind them.
:::

:::{grid-item-card} How it works
:link: architecture
:link-type: doc

Written in C with MSXgl: the code, the memory, and the video pages of both versions.
:::

:::{grid-item-card} Contribute
:link: contributing
:link-type: doc

Build it, change the words or the artwork, and send a pull request.
:::

::::

```{toctree}
:caption: Play
:hidden:

play/install
play/how-to-play
play/releases
changelog
```

```{toctree}
:caption: Behind the game
:hidden:

game-design
architecture
memory-map
decisions/README
```

```{toctree}
:caption: Contribute
:hidden:

contributing
getting-started
assets
words
roadmap
msx1-plan
```
