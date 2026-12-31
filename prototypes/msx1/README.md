# MSX1 effects test

Proves the two risky effects of the MSX1 version: tiles that flip without colour clash, and night falling line by line without a palette. It plays by itself and repeats.

```sh
make run                                  # cartridge, on C-BIOS
make rundisk MACHINE=<an MSX1 with a disk drive>
```

`rundisk` needs a machine whose BIOS files you have: C-BIOS cannot read disks. It uses the folder `emul/dos1` as the disk, so no disk image is needed. On a Mac, an error about DskTool at the end of the build is expected and harmless.

## Measured

In WebMSX, on a Japanese or American (60 Hz) and a European (50 Hz) MSX1:

| Effect | Frames | Best possible |
|---|---|---|
| Flip a row of five tiles | 38 | 38 |
| Night falls, 192 lines | 96 | 96 |
| Draw one tile | 0.62 (0.52 at 50 Hz) | |

The numbers are in `g_Timing`. Find its address in `out/msx1test.map` and read three 16-bit values with a debugger: 60 tiles, one row, one nightfall.

Still visible: now and then a tile shows half-drawn for one frame.

The full plan is in `docs/msx1-plan.md`.
