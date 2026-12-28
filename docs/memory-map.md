# Memory map

## ROM: 512 KB, 64 segments of 8 KB

| Segments | Contents | Used |
|---|---|---|
| 0 to 2 | Program, with the sound effects and the music | 14.5 of 24 KB |
| 3 | Empty. Keep it so | |
| 4 to 7 | `title.bin` | 27 KB |
| 8 to 11 | `game.bin`, the background | 27 KB |
| 12 to 15 | `atlas.bin`, tiles and fonts | 17.5 KB |
| 16 to 23 | English words | 1 segment |
| 24 to 31 | Portuguese words | 1 segment |
| 32 to 39 | Spanish words | 1 segment |
| 40 to 43 | `logo.bin`, the title's flipping letters | 27 KB |
| 44 to 63 | Free: 160 KB | |

Segments are set in one place, `files.rawFiles` in `letrasol.msxproj`. `make assets` reads it, writes `gen/layout.h`, and stops if two files overlap.

Each language has 8 segments, enough for about 21,800 words.

## What the CPU sees

| Address | Contents |
|---|---|
| 0000h to 3FFFh | BIOS |
| 4000h to 9FFFh | Program: banks 0 to 2 |
| A000h to BFFFh | Data window: bank 3, set by `Bank_Map` |
| C000h to FFFFh | RAM |

The program must end before A000h. If it grew into bank 3, mapping a segment would replace code that is running. `make build` checks this. If you reach the limit, move constant data into a segment.

## Video memory: 128 KB, 4 pages

| Page | Contents |
|---|---|
| 0 | The screen |
| 1 | Clean background, for redrawing the screen and hiding messages |
| 2 | Atlas, the source of every tile and letter |
| 3 | The title's flipping letters: each tile the animation shows, at four heights, then what is behind them. Lines 216 to 255 are free |

One segment holds exactly 64 lines of SCREEN 5, so a picture loads as 64 + 64 + 64 + 20.

## Palette

| Colours | Use |
|---|---|
| 0 | See-through when copying from the atlas |
| 1 to 5 | Interface: panel, grey, green, yellow, white |
| 6 to 14 | Scenery |
| 15 | Shadows and silhouettes |

Night changes colours 6 to 15 only, so tiles and text stay readable.
