---
myst:
  html_meta:
    description: "Every LETRASOL release, ready to play in WebMSX or download, and the development build of the latest change."
---

# Releases

A version is the day of its release and its number that day, such as `20261228.1`. The MSX2 version shows it on the About page: press **F2** on the title.

Each release has two files: `letrasol.rom` for the MSX2 and `letrasol.dsk` for the MSX1. [Which version?](install.md#which-version) helps you choose. The first releases have no MSX1 version.

## Latest release

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play on MSX2
```
```{button-link} https://github.com/ericof/letrasol/releases/latest/download/letrasol.rom
:color: primary
:outline:

{octicon}`download;1.1em;sd-mr-1` Download letrasol.rom
```
:::

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX1A&DISK=https://ericof.github.io/letrasol/latest/letrasol.dsk
:color: warning
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play on MSX1
```
```{button-link} https://ericof.github.io/letrasol/latest/letrasol.dsk
:color: primary
:outline:

{octicon}`download;1.1em;sd-mr-1` Download letrasol.dsk
```
:::

Until a release has the MSX1 version, its buttons give the development build.

## Development build

The game as it is on `main`, rebuilt after every change. It may have new features, and new bugs.

```{include} ../_generated/development.md
```

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX2&ROM=https://ericof.github.io/letrasol/main/letrasol.rom&CARTRIDGE1_FORMAT=ASCII8
:color: secondary
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play on MSX2
```
```{button-link} https://ericof.github.io/letrasol/main/letrasol.rom
:color: secondary
:outline:

{octicon}`download;1.1em;sd-mr-1` Download letrasol.rom
```
:::

:::{div} ls-play
```{button-link} https://webmsx.org/?MACHINE=MSX1A&DISK=https://ericof.github.io/letrasol/main/letrasol.dsk
:color: secondary
:shadow:

{octicon}`play;1.1em;sd-mr-1` Play on MSX1
```
```{button-link} https://ericof.github.io/letrasol/main/letrasol.dsk
:color: secondary
:outline:

{octicon}`download;1.1em;sd-mr-1` Download letrasol.dsk
```
:::

## Every release

```{include} ../_generated/releases.md
```

What changed in each one is in the [changelog](../changelog.md).
