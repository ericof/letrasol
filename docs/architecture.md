# Architecture

```
main.c ── screens.c ─┬─ board.c ──── video.c ─┬─ bank.c ── ROM segments
                     ├─ logo.c ──────┘        └─ VDP
                     ├─ controls.c
                     ├─ rules.c
                     ├─ lexicon.c ── bank.c
                     └─ sound.c ──── music.c ──── PSG, from the screen interrupt
```

| File | What it does | Knows about the MSX |
|---|---|---|
| `src/main.c` | Starts everything | yes |
| `src/screens.c` | Title with its buttons, About page, round, win and lose | yes |
| `src/board.c` | Draws tiles and the on-screen keyboard | through `video.h` |
| `src/video.c` | Pictures, text, palette, all VDP commands | yes |
| `src/logo.c` | The title's animation | through `video.h` |
| `src/controls.c` | Turns key presses into letters and actions. F1 turns the music on and off; F2 opens the About page | yes |
| `src/sound.c` | Sound effects, and the screen interrupt that plays them and the music and watches the keys | yes |
| `src/music.c` | The music player | yes |
| `src/bank.c` | Reads ROM segments | yes |
| `src/rules.c` | Scores guesses, keeps statistics | **no** |
| `src/lexicon.c` | Finds words in the packed lists | **no** |
| `gen/` | Data made by `make assets`. Never edit it | no |

`rules.c` and `lexicon.c` are plain C. `make test` compiles them for your computer and checks them there, which takes a second and needs no emulator.

## The MSX1 version

A separate program, in `msx1/src/`. It shares `data/`, `src/rules.c`, `src/controls.c` and `src/music.c`.

| File | What it does | Knows about the MSX |
|---|---|---|
| `main.c` | Starts everything | yes |
| `screens.c` | The title and the rounds | yes |
| `board.c` | Tiles, on-screen keyboard, messages and result panel | yes |
| `boot/loader.asm` | Starts the game from Disk BASIC, then stands in for MSX-DOS | yes |
| `disk.c` | Reads files | yes |
| `video.c` | SCREEN 2, text and sprites | yes |
| `scene.c` | Night, day, the sea, the stars and the confetti | yes |
| `logo.c` | The title's animation | yes |
| `sound.c` | The screen interrupt: tiles, keyboard, joysticks, music and effects | yes |
| `scores.c` | The scores, saved in `LETRASOL.SCO` | yes |
| `places.h` | Where the words and the day colours are in memory | yes |
| `stick.c` | The joysticks | yes |
| `stop.c` | Says what is wrong with the disk, and starts again | yes |
| `lexicon.c` | Finds words in the packed list | **no** |

The disk has no MSX-DOS, which belongs to Microsoft. `AUTOEXEC.BAS` loads `LETRASOL.BIN`: the loader, a small kernel, and the game, which MSXgl builds as an MSX-DOS program. `tools/pack_msx1.py` puts them together and makes the disk.

| Address | What is there |
|---|---|
| 0000h | Jumps to the kernel, where MSX-DOS would have its own |
| 0100h | The program and its variables, up to 20.75 KB |
| 5400h | The words of one language, up to 22 KB |
| AC00h | The day colours of the game's picture. Files also pass through here |
| C400h | The night colours, then what the result panel hides, then the music |
| up to D800h | The stack |
| D800h | The kernel. It switches to the BIOS and the disk's ROM, and back |

`places.h` has the addresses, and `tools/check_msx1.py` keeps the program within its budget.

Three things are unlike the MSX2 version:

- **The interrupt goes through the jump at 0038h.** The hooks of the BIOS run with the BIOS in place of the program.
- **While the disk is read, the BIOS gets the interrupts** and the program none. `Controls_CatchUp` then counts what was typed meanwhile.
- **The colours of the sky at a tile's edge come from `GAME.DAY`** in memory, never from video memory.

The texts, the tables and the effects are in `msx1/gen/text.c`, `tables.c` and `songs.c`, and the notes of the music on the disk, in `MUSIC.DAT`.

## A round

1. `PlayRound` picks an answer from the language's list.
2. It copies the clean background from page 1 to the screen, then draws the board and keyboard.
3. `ReadGuess` collects five letters and asks `Lexicon_Accepts` whether they can be played.
4. `Rules_Score` marks the letters, and `Board_Reveal` shows them one at a time.
5. After a win or six guesses, the result panel covers the keyboard. A loss also fades the palette to night.

## Letters are numbers

A is 0, N is 13, **Ñ is 14**, O is 15 and Z is 26. The same number finds the letter in the word lists, in the fonts and on the keyboard. The order is set by `ALPHABET` in `tools/words.py`.

## Rules to keep

- **Set every static variable in an `Initialize` function, even to zero.** RAM holds junk at power-on and MSXgl does not clear it. `static bool s_Done = FALSE;` compiles, works in some emulators, and fails on others.
- **Watch 8-bit counters.** `for (u8 y = 0; y < 212; y += 64)` never ends, because 192 + 64 wraps to 0.
- **Only `video.c` talks to the VDP**, apart from turning the display on and off and setting the palette.
- **After `Bank_Map`, use the address before anything else reads a segment.** There is only one window.
- **The screen interrupt must never read a segment.** `sound.c` hooks H.TIMI and plays `g_Sfx` and `g_Music` every frame, so both stay in `gen/data.c`, in banks 0 to 2. It also calls `Controls_Poll`, so a quick tap counts while the game is busy drawing. Change what it reads with interrupts off, as `Sound_Play` and `Controls_Read` do.
