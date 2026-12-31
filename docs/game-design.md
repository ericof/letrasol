---
myst:
  html_meta:
    description: "The design of LETRASOL: a sunset in sixteen colours, the screens before and after the game existed, the night palette, and Vivaldi on the MSX's sound chip."
---

# Game design

LETRASOL is a word game at sunset. Each round is played in front of the sea, with palm trees and the sun going down. Win and the sun stays; lose and night falls.

## The screens, first drawn in Python

Before the game had any code, `tools/art.py` drew its screens as mock-ups, in the 256 × 212 pixels and 16 colours of SCREEN 5. The same file still draws the pictures the game loads, so what the mock-ups show is what the MSX shows. `make design` redraws them.

::::::{tab-set}

:::::{tab-item} Mock-ups
::::{grid} 2
:gutter: 2

:::{grid-item}
```{image} design/en/title.png
:alt: Mock-up of the title screen.
:class: pixel
```
:::

:::{grid-item}
```{image} design/en/game.png
:alt: Mock-up of a round in progress.
:class: pixel
```
:::

:::{grid-item}
```{image} design/en/win.png
:alt: Mock-up of a won round.
:class: pixel
```
:::

:::{grid-item}
```{image} design/en/lose.png
:alt: Mock-up of a lost round at night.
:class: pixel
```
:::

::::
:::::

:::::{tab-item} In the game
::::{grid} 2
:gutter: 2

:::{grid-item}
```{image} _static/screens/title.png
:alt: The title screen in openMSX.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/game.png
:alt: A round in progress in openMSX.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/win.png
:alt: A won round in openMSX.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/lose.png
:alt: A lost round at night in openMSX.
:class: pixel
```
:::

::::
:::::

::::::

The pictures in this documentation come from the real game: `make screenshots` plays a few rounds in openMSX and takes them.

## Sixteen colours, day and night

SCREEN 5 shows 16 colours at a time, chosen from 512. LETRASOL gives six of them to the interface and ten to the scenery. Night changes only the scenery's colours, so the tiles and the text stay readable: the game turns day into night, and back, by fading between two palettes, without redrawing a pixel.

```{include} _generated/palette.md
```

## The title

The logo is made of tiles, like the board. While the menu waits for a key, two letters flip to green, SOL glows, night falls as every letter turns grey, and day comes back.

```{image} _static/screens/title.gif
:alt: The title animation.
:class: pixel
:width: 480px
```

## Music and sound

The music is a medley of short themes from Antonio Vivaldi's *The Four Seasons* (1725), one for each season, arranged for the MSX's sound chip as a melody and a bass. Each piece follows the form AABA: Vivaldi's theme, again, a new phrase in its spirit, and the theme to close. The notes are written as text in `data/music.toml`.

The sound effects (a key, a tile turning, an error, a win and a loss) are in `data/effects.sfx.json`, a file that MSXDEVStudio's effects editor opens. Both play from the screen interrupt, at the same tempo on 50 Hz and 60 Hz machines.

## The MSX1 version

[The MSX1 version](msx1-plan.md) follows the rules of that machine's SCREEN 2: 256 × 192 pixels, 15 fixed colours, and only two colours in each strip of 8 × 1 pixels. `tools/art_msx1.py` drew it as mock-ups first, in `docs/design/msx1`, and still draws the pictures it loads. These are from the game, taken by `make msx1-screenshots`.

::::{grid} 2
:gutter: 2

:::{grid-item}
```{image} _static/screens/msx1-title.png
:alt: The title screen of the MSX1 version.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/msx1-game.png
:alt: A round in progress on the MSX1.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/msx1-win.png
:alt: A won round on the MSX1, with confetti.
:class: pixel
```
:::

:::{grid-item}
```{image} _static/screens/msx1-lose.png
:alt: A lost round on the MSX1, at night.
:class: pixel
```
:::

::::

An MSX1 has no palette to fade, so night falls line by line: the game looks up each strip's night colour and writes it, going around the tiles already played. The tiles are 22 pixels wide in a cell of 24, so that the letter, the tile and the sky never meet in one strip.

## Why it is built this way

The choices that would be hard to change, such as SCREEN 5 on an ASCII-8 cartridge, reading the keyboard through the BIOS, or versions named by date, are in [Decisions](decisions/README.md). How the code fits together is in [How it works](architecture.md).
