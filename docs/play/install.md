---
myst:
  html_meta:
    description: "Play LETRASOL in your browser with WebMSX, in an MSX emulator such as openMSX, or on a real MSX2 from a flash cartridge."
---

# Install and run

LETRASOL is a cartridge for the MSX2: a 512 KB ROM file, `letrasol.rom`. You can play it in three ways.

## Which version?

| Your computer | Version | State |
|---|---|---|
| MSX2, MSX2+ or turbo R | `letrasol.rom`, a cartridge | Ready to play: read on |
| MSX1 with 64 KB of RAM and a disk drive | A disk | Being made: nothing to download yet, but you can [build it](../getting-started.md#the-msx1-version) |

The MSX1 version is a separate game file, with its own pictures: see [how it will look](../game-design.md#the-msx1-version) and [the plan](../msx1-plan.md). The rest of this page is about the MSX2 version.

## In your browser

Nothing to install. [WebMSX](https://webmsx.org/) emulates an MSX2 in the browser and loads the latest release:

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play the latest release
```
```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://ericof.github.io/letrasol/main/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: secondary
:outline:

Play the development build
```
:::

The game starts by itself after a few seconds. Click the screen first, so that it receives your keys.

## In an emulator

[Download `letrasol.rom`](https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom), then open it as a cartridge in any MSX2 emulator. If the emulator asks for the cartridge type, or *mapper*, choose **ASCII 8K**.

With [openMSX](https://openmsx.org/), from a terminal:

```sh
openmsx -machine C-BIOS_MSX2 -carta letrasol.rom -romtype ascii8
```

`C-BIOS_MSX2` is the free machine that comes with openMSX. If you have the BIOS files of a real MSX2, name it instead, for instance `-machine Philips_NMS_8250`.

## On a real MSX2

Write `letrasol.rom` to a flash cartridge that can run ASCII-8 ROMs of 512 KB, and turn the computer on with it in a slot.

The game needs:

- an MSX2, MSX2+ or turbo R;
- 128 KB of video memory, which most MSX2 computers have;
- a 50 Hz or 60 Hz machine: the music plays at the same speed on both.

Any keyboard layout works: the game reads the characters the keys type, not their positions.

## Other versions

Every release, and the development build of the latest change, is on the [releases page](releases.md).
