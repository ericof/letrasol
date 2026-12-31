---
myst:
  html_meta:
    description: "Play LETRASOL in your browser with WebMSX, in an MSX emulator such as openMSX, or on a real MSX2 or MSX1."
---

# Install and run

LETRASOL comes in two versions of the same game: a cartridge for the MSX2, and a disk for the MSX1. You can play either in your browser, in an emulator, or on a real computer.

## Which version?

| | MSX2 version | MSX1 version |
|---|---|---|
| File | `letrasol.rom`, a 512 KB cartridge | `letrasol.dsk`, a 720 KB disk |
| Runs on | MSX2, MSX2+ and turbo R, with 128 KB of video memory | Any MSX with 64 KB of RAM and a disk drive |
| Picture | 16 colours chosen for the game | The MSX1's 15 fixed colours |
| Scores | Kept while the computer stays on | Saved on the disk |
| Joystick | No | Yes |

::::{grid} 1 1 2 2
:gutter: 3

:::{grid-item}
```{image} ../_static/screens/game.png
:alt: The MSX2 version, with a round in progress.
:class: pixel
```
MSX2
:::

:::{grid-item}
```{image} ../_static/screens/msx1-game.png
:alt: The MSX1 version, with a round in progress.
:class: pixel
```
MSX1
:::

::::

In the browser or in an emulator, choose the one you like: the MSX2 version has the richest picture. The words, the texts and the music are the same. [How to play](how-to-play.md#the-two-versions) says what else differs.

## In your browser

Nothing to install. [WebMSX](https://webmsx.org/) emulates the computer in the browser and loads the game:

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play the MSX2 version
```
```{button-link} https://webmsx.org/?MACHINE=MSX1A&DISK=https://ericof.github.io/letrasol/latest/letrasol.dsk
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play the MSX1 version
```
:::

The game starts by itself: after a few seconds for the MSX2 version, and about 15 for the MSX1 version, which loads from its disk. Click the screen first, so that it receives your keys.

## In an emulator

### The MSX2 version

[Download `letrasol.rom`](https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom), then open it as a cartridge in any MSX2 emulator. If the emulator asks for the cartridge type, or *mapper*, choose **ASCII 8K**.

With [openMSX](https://openmsx.org/), from a terminal:

```sh
openmsx -machine C-BIOS_MSX2 -carta letrasol.rom -romtype ascii8
```

`C-BIOS_MSX2` is the free machine that comes with openMSX. If you have the BIOS files of a real MSX2, name it instead, for instance `-machine Philips_NMS_8250`.

### The MSX1 version

[Download `letrasol.dsk`](https://ericof.github.io/letrasol/latest/letrasol.dsk), then put it in the first drive of an emulated MSX1 with 64 KB of RAM and a disk drive. With openMSX, for example:

```sh
openmsx -machine Gradiente_Expert_DD_Plus -diska letrasol.dsk
```

A disk needs the BIOS files of a real machine: C-BIOS, which comes with openMSX, cannot read disks. If you do not have them, play it in the browser.

## On a real MSX2

Write `letrasol.rom` to a flash cartridge that can run ASCII-8 ROMs of 512 KB, and turn the computer on with it in a slot.

The game needs:

- an MSX2, MSX2+ or turbo R;
- 128 KB of video memory, which most MSX2 computers have;
- a 50 Hz or 60 Hz machine: the music plays at the same speed on both.

Any keyboard layout works: the game reads the characters the keys type, not their positions.

## On a real MSX1

:::{note}
The MSX1 version has been tested in emulators only, openMSX and WebMSX. If you try it on a real computer, [tell us how it went](https://github.com/ericof/letrasol/issues).
:::

Write `letrasol.dsk` to a 720 KB disk, or copy it to a floppy drive emulator, such as a Gotek. Put it in the first drive and turn the computer on: Disk BASIC starts the game.

The game needs:

- 64 KB of RAM, and a disk drive with its Disk BASIC;
- the disk to be writable, to save your scores. It also plays from a write-protected disk, without saving them.

If it says that there is not enough memory, another device has taken some of it. Hold **Ctrl** while the computer starts: it then keeps no memory for a second drive.

Leave the disk in the drive while you play, and do not turn the computer off while the drive is working: the scores are saved when you go back to the title.

## Other versions

`letrasol.dsk` here is from the newest release that has it. Before the first one, it is the development build. Every release, and the development build of the latest change, is on the [releases page](releases.md).
