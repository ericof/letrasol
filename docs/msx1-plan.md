# LETRASOL for MSX1: implementation plan

This plan is written for Claude Code. Do one phase at a time. At the end of each, run its checks, commit, and stop for Érico to look at the result.

## Goal

A version of LETRASOL for a plain MSX1 with 64 KB of RAM and a disk drive. One disk holds English, Portuguese and Spanish. It should look as good as an MSX1 can.

**Reference pictures:** `docs/design/msx1/`. **Working example of the hard effects:** `prototypes/msx1/`.

## Read first

1. `CLAUDE.md` and `docs/architecture.md`: the project's rules, which all apply here.
2. `prototypes/msx1/README.md`, then `src/main.c` and `export.py` there.
3. `tools/art_msx1.py`: how the pictures obey the hardware.

## Decisions for Érico

Use the default if there is no answer. Ask again before phase 8 for the first one.

| Question | Default |
|---|---|
| How does the released disk start? `MSXDOS.SYS` and `COMMAND.COM` belong to Microsoft | **Decided:** from `AUTOEXEC.BAS`, in Disk BASIC. See phase 4 |
| Disk size | 720 KB, but keep the files under 340 KB so that a 360 KB disk stays possible |
| Joystick in the first release? | Yes, in phase 5 |

## What is already proven

Measured in WebMSX on emulated MSX1 machines. The prototype and phase 3 also run in openMSX, on a Gradiente Expert DD Plus. Nothing has run on real hardware.

- Tiles flip with no colour clash: a row takes 38 frames, the best possible.
- Night falls line by line around played tiles: 96 frames, the best possible.
- Drawing one tile takes 0.62 of a frame at 60 Hz. The first version took 2.2, because it did arithmetic for each line. **Look things up; do not compute them.**
- The same program works as a cartridge and as an MSX-DOS program on a disk, at the same speed.
- MSXgl can compile files outside the project folder, so `src/rules.c` can be shared: `"../src/rules"` in `ProjModules`.
- Under MSX-DOS 1 with WebMSX's disk drive, or the Expert DD Plus's, programs can use 0100h to D606h: 53 KB. A machine with other disk hardware may offer less.

## Hardware rules

- SCREEN 2, 256x192. **Two colours in each strip of 8x1 pixels.** 15 fixed colours, no palette.
- 32 sprites of 16x16, one colour each, **4 on a line**. Empty lines of a sprite count.
- 16 KB of video memory: one screen only, with no second page to prepare things on.
- While the screen is on, leave 29 cycles between bytes. MSXgl's `VDP_WriteVRAM_16K` does. Hand-written loops must too.
- Disk access stops interrupts, and with them music and animation. **Never touch the disk during a round.**

| Video memory | Use |
|---|---|
| 0000h to 17FFh | Patterns |
| 1800h to 1AFFh | Names: 0 to 255, three times |
| 1B00h to 1B7Fh | Sprite positions |
| 2000h to 37FFh | Colours |
| 3800h to 3FFFh | Sprite shapes |

## The tile

Do not change this layout without redoing the clash check.

A cell is 24 pixels wide: three strips. The tile covers pixels 0 to 21 and the 10-pixel letter covers 6 to 15.

| Strip | Contains |
|---|---|
| Left | Tile and letter; on the first and last lines, tile and sky |
| Middle | Tile and letter |
| Right | Tile and sky. Its pattern never changes |

Tiles are 20 lines high, one every 22 lines, starting at line 19. Each line may have its own colour, which gives the light top and dark foot.

## Memory budget

| Part | Limit |
|---|---|
| Program, constant tables and effects | 19.25 KB |
| Music | 2 KB |
| Words, one language | 22 KB |
| Day colours, for the sky and nightfall | 6 KB |
| Night tables | 0.5 KB |
| What the result panel hides | 1 KB |
| Variables | 1.5 KB |
| Stack | 1.4 KB, of which 0.2 are used |
| **Total** | **54 KB**, from 0100h to D800h |

The build must fail when a part passes its limit.

## Layout

```
msx1/
  project_config.js   Machine "1", Target "DOS1"
  msxgl_config.h      start from prototypes/msx1
  Makefile            build, run, clean; also called from the main one as msx1-build, msx1-run
  src/                main, screens, board, video, disk, lexicon
  gen/                made by tools/build_msx1.py, committed
tools/build_msx1.py   pictures, texts and words for MSX1
tests/test_msx1.py
```

Shared with the MSX2 version, not copied: `src/rules.c`, `src/controls.c` (with a small part of its own for MSX-DOS), `data/`, `tools/words.py`, `tools/art.py`.

---

## Phase 1: pictures and words, on the computer only: done

The files are in `msx1/gen/disk/`: `TITLE.PAT`, `TITLE.COL`, `GAME.PAT`, `GAME.COL`, `GAME.DAY` with the day colour codes, `NIGHT.TAB` with the two night tables, and `WORDS.EN`, `.PT` and `.ES`. The far hills turn blue at night, which left no strip without an exact night colour. `strip` and `pack_words` in `tools/build_msx1.py` describe the formats.

**Do**

1. Write `tools/build_msx1.py`. Reuse the logic of `prototypes/msx1/export.py`. Extend `build_assets.py --check` or add the same option here.
2. Write each picture as two files, patterns and colours, 6144 bytes each: `TITLE`, `GAME`. The game picture has an empty board, no language code and no count.
3. Keep the prototype's codes in the day colours: `0x00` leave alone, `0xN0` change only the sky, anything else replace.
4. Make night a lookup: two tables of 256 bytes, one for the sky (lines 0 to 117) and one for the sea, from day colour to night colour. In the prototype, 83 strips do not fit this, because the far hills share magenta with the sky but turn black. Give the hills a night colour of blue, or another day colour, until none are left.
5. Write the words in the format below, one file per language.

**Word file**

| Part | Size |
|---|---|
| `L1` | 2 bytes |
| Flags: bit 0 = refuse unknown words | 1 byte |
| Number of words, number of answers | 2 + 2 bytes |
| Index: for each first pair of letters, the offset of its words; plus one for the end | 730 x 2 bytes |
| Words, in order | about 1.5 bytes each |
| One bit per word: can it be an answer? | words / 8 bytes |

The last three letters are a number from 0 to 19,682. Store the difference from the previous word of the same pair, or from 0 for the first. Below 128, use one byte. Otherwise use two: `0x80 | high`, then `low`.

On a 4,389-word English list the differences take 1.55 bytes a word, and longer lists do better. With no `accepted.txt`, store only the answers and clear the flag.

**Check**

- A test unpacks every word file and gets back exactly the original lists.
- A test finds that every strip of every picture has at most two colours, and that night is exact for every strip.
- A test makes each language's words fit in 22 KB, and says how many words to remove if not.
- All existing tests still pass.

**Not now:** any code for the MSX.

## Phase 2: the word search: done

**Do**

1. Write `msx1/src/lexicon.c` in plain C, with no MSX calls: `Lexicon_Accepts(data, letters)` and `Lexicon_GetAnswer(data, n, letters)`.
2. To get answer `n`, walk the words and count the answer bits.

**Check**

- Host tests like those in `tests/test_rules.py`: every word is found, near misses are not, every answer comes back right. Include Ñ, the first and last words, and pairs with no words.

**Not now:** speed. Measure it in phase 4.

## Phase 3: load from disk and show: done

`make msx1-run` starts it. Two things differ from the list below, because of what the emulated machines showed:

- Pictures are read whole, into the place of the day colours, not through 512 bytes. The title then takes 1.5 seconds on the Expert instead of 5.3: in pieces, the disk turns once more for each.
- A disk error never goes back to MSX-DOS. The turbo R's disk ROM asks for ever when the answer is "ignore" and there is no disk. `disk.c` returns straight to the game with the stack it had before the call.

For now, a key on the title goes back to MSX-DOS.

**Do**

1. Create the `msx1/` project for `DOS1`.
2. Write `disk.c`: read a file into RAM, and read a file into video memory through a 512-byte buffer. MSX-DOS 1 has no file handles, so use the FCB functions in MSXgl's `dos.h`; `projects/samples/s_dos.c` shows them.
3. Show the title: screen off, load patterns and colours, screen on.
4. If a file is missing or cannot be read, return to text mode, name the file and wait for a key.
5. At start, read the top of memory from address 0006h. Stop with a clear message if there is too little.

**Check**

- The title matches `docs/design/msx1/en/title.png`, apart from the selected language.
- Rename a file: the message names it, and nothing crashes.
- Start twice in a row without turning the machine off.

**On a Mac:** MSXgl's disk image tool does not run. Use the folder `emul/dos1` as the disk, as `make rundisk` does in the prototype.

## Phase 4: a full game: done

`make msx1-run` plays rounds in English. Measured in openMSX on the Expert DD Plus, at 60 Hz:

| What | Frames |
|---|---|
| A row flips | 38 |
| "Is this a word?", with 8,507 words | 2.5 at most |
| Finding an answer, with 8,507 words | 19 |
| Clearing the board for a new round | 21 to 30 |

The same rounds play on a Panasonic FS-A1GT. What differs from the list below:

- An absent key is drawn again, not only coloured: it is dark blue on black, and the other keys are black on a colour.
- `src/controls.c` has a small part for MSX-DOS, which cannot call the BIOS directly. The MSX2 ROM is the same byte for byte.
- A key tapped for less than about a tenth of a second while the disk is being read can be lost: the disk stops interrupts.

**No MSX-DOS.** Of 60 old MSX1 disks, taken evenly from a collection of 3,145, 47 start from `AUTOEXEC.BAS` and need no Microsoft file. This one now does too: `msx1/boot/loader.asm` loads the game and answers its few calls to MSX-DOS. The program no longer has to stay below 4000h.

On the turbo R, a disk pulled out in the middle of a read stops the game for good: that computer's disk ROM waits for the next byte for ever. Between two reads, and on the Expert at any time, the game names the file and starts again.

**Do**

1. Move the prototype's `DrawTile`, `FlipRow` and sprite set-up into `board.c` and `video.c`. Keep the lookup tables and the steady beat: wait for a moment in time, not for a delay after the work.
2. Text: write 5x7 letters by changing patterns and colours. The black areas of the pictures are where text goes.
3. Colour the keyboard after each guess. Only the colour table changes.
4. Connect input, rules and words. The flow is the same as `src/screens.c`.

**Check**

- Play a win and a loss in English. Guess a word with a repeated letter.
- A row still flips in 38 frames.
- After Enter, the answer to "is this a word?" comes within 6 frames with a full word list.
- Typing fast loses no letters.

**Documentation**

- Publish the development build of the MSX1 version beside the MSX2 one, and offer both on the site. First check how WebMSX opens a disk from an address, and that its MSX1 starts it. Done with phase 8.

**Not now:** nightfall, confetti, sound, other languages.

## Phase 5: languages and controls: done

- The words load after the choice, not behind the title, and stay in memory for the next time. Five small tiles show the progress.
- The arrow keys or a joystick move a red frame over the on-screen keyboard. It appears the first time they are used. The space bar or the first button presses the key; the second button deletes.
- A whole round in Spanish was played with only the joystick, Ñ included. The test puts the joystick's state in place of what the sound chip answers: no real joystick has been tried.

**Do**

1. Language menu on the title. Load the words and texts of the chosen one while the title stays on the screen, and show progress.
2. The Spanish keyboard has Ñ. Its middle row starts 8 pixels further left.
3. A cursor sprite on the on-screen keyboard, moved by arrow keys or joystick.
4. Esc returns to the title.

**Check**

- Play a round in each language. Change language five times in one session.
- Play a whole round with only the joystick, including Ñ.

## Phase 6: make it beautiful: done

- Nightfall and daybreak take 96 frames each, with the board full and the music playing.
- The confetti falls in 4 lanes, and the sprites of a lane never share a line. So there are never more than 4 on a line, and nothing has to change order or flicker.
- The tiles of a flip are prepared first, and go out in the interrupt: 3 tiles in 5.2 ms on the Expert. The screen gets to the first row after 5.7 ms.
- The big tiles of the title start right after the interrupt too, but take longer than that. The right side of one can be a frame late.
- Do not raise the compiler's `CompileComplexity`: with it, SDCC 4.6 made wrong code for a loop of `video.c`.

**Do**

1. Nightfall on a loss, from the prototype, with the night tables of phase 1. Then the moon's craters and the stars.
2. Daybreak before the next round, from the day colours in memory.
3. Confetti on a win: 32 sprites with several scraps in each, falling at different speeds. Never more than 4 on a line: change the order of the sprites each frame if they meet.
4. Glints moving on the sea: change a few colour bytes each frame.
5. The title's letters flip as in `docs/design/title-animation.gif`, and SOL changes to moonlight.
6. Remove the last flaw of the prototype: a tile sometimes shows half-drawn for a frame. Prepare the bytes first, then write them right after the vertical interrupt.

**Check**

- Nightfall stays at 96 frames, with the board half full and completely full.
- Record a win and a loss at 60 and 50 Hz. No flicker, no half tiles.
- The tile colours are still right after nightfall and daybreak.

## Phase 7: sound and saved scores: done

- The music and the effects are the MSX2 version's: `src/music.c`, `data/music.toml` and `data/effects.sfx.json`. F1 turns the music off and on. It moves one step in every frame, also while tiles flip and night falls, and stops while the disk is read.
- The scores are saved behind the title, which takes 0.9 seconds. The disk comes with an empty `LETRASOL.SCO`, because making a new file takes 2.4.
- A full or write-protected disk is told once, at the bottom of the title, with the text of `[unsaved]` in `data/text.toml`.
- The wins by number of guesses are in the file, and nothing shows them yet.

**Do**

1. Sound effects, then one looping song, played from the vertical interrupt. Load both before the first round.
2. Statistics per language: played, won, streak, best streak, and wins by number of guesses.
3. Save them to `LETRASOL.SCO` when the player returns to the title, not after each round. Stop the music first.
4. If the disk is write-protected or full, say so once and go on.

**Check**

- The song keeps its speed while tiles flip and night falls.
- Scores survive a restart. The game works with a write-protected disk and with no score file.

## Phase 8: release

**Done**

- The disk starts from `AUTOEXEC.BAS`, with nothing of Microsoft's on it. `tools/pack_msx1.py` makes the image, on any computer.
- CI builds the disk, each release publishes it next to `letrasol.rom`, and the site has the disk of every release and of the development build.
- The home page, [Install and run](play/install.md), [Releases](play/releases.md) and the README offer both versions, to play in the browser or download. The MSX1 buttons use the site's `latest/letrasol.dsk`. Until a release has the disk, that is the development build, so the buttons always work.
- [How to play](play/how-to-play.md#the-two-versions) says where the two differ. `make msx1-screenshots` takes the pictures. It is not part of `make screenshots` because it needs BIOS files.
- A lost round was played in WebMSX 6.0.8 on its American, European and Japanese MSX1 and on its MSX2, and won and lost rounds in openMSX on a Gradiente Expert DD Plus and a Panasonic FS-A1GT.

**Still to do**

1. Test on a real MSX1. The Gradiente Expert and Sharp Hotbit, with 64 KB, are the first targets. No real joystick has been tried either.
2. See if the absent letters on the keyboard, dark blue on black, can be read on a real television. If not, use grey.
3. Record the licence of each word list.
4. The release itself.

**Known limits**

- On a turbo R, taking the disk out while it is being read stops the computer: its own disk ROM waits for ever.
- On the title, a big tile can be torn for one frame while it flips.
- Turning the computer off while it saves can spoil the score file. The game then starts from zero.

---

## Rules for every phase

- **Measure in frames.** Keep `g_Timing` or something like it. "It looks fine" is not a check.
- **Test on two BIOSes.** Memory is not clean at power-on, and one BIOS may hide it. C-BIOS works for a cartridge build but cannot read disks.
- Set every static variable in an `Initialize` function, even to zero.
- Read MSXgl's output. It can print errors and still exit with 0.
- Do not change the MSX2 game. If shared code must change, run `make check` and build both.
- Do not guess MSXgl's function names. Look in `engine/src`.
