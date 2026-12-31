# Roadmap

Each step ends with something you can run. Do them in order, or pick one: only step 4 depends on another.

**For every step:** `make check` passes, `make build` gives no new warnings, and the game still plays on both C-BIOS and a real MSX2 BIOS.

## Done: 0.1

Title with language menu, full rounds, repeated letters scored correctly, win and lose screens, statistics while the machine is on.

## 1. Flip the tiles

Turn each tile over when a guess is revealed.

- **Do:** in `Board_Reveal`, draw the tile at 14, 8 and 2 lines high, change its colour, then grow it back.
- **How:** as the title does (`src/logo.c`): draw the tile at each height in Python and keep those in video memory, below the atlas on page 2. One HMMM for each line is too slow.
- **Check:** no flicker at 50 or 60 Hz, and a full row takes about a second.
- **Not now:** the title.

## 2. Sound effects: done

Key, flip, error, win and lose, in `data/effects.sfx.json` (MSXDEVStudio's effects editor opens it), played by ayFX from the screen interrupt in `src/sound.c`. Typing is never delayed, and no note is left hanging.

## 3. Joystick and cursor keys

- **Do:** a cursor on the on-screen keyboard, moved by arrows or joystick. This is also the only way to type Ñ on many keyboards.
- **Check:** a whole round can be played without the keyboard. Typing still works.

## 4. Music: done, one check left

A theme from each of Vivaldi's Four Seasons, in `data/music.toml`, played by `src/music.c` from the same interrupt, with the effects over it. F1 turns it off and on. The music is in banks 0 to 2, so the interrupt never touches the data window, and the songs last the same at 50 and 60 Hz.

- **Still to check:** ten rounds with a full `accepted.txt`, once there is one. No wrong "unknown word", and no slowing while pictures load.

## 5. Save the statistics

- **Do:** keep the six bytes of `Stats` in the clock chip's battery memory.
- **How:** MSXgl's `clock` module, `RTC_SaveDataSigned`. Turn on `RTC_USE_SAVESIGNED`, the ROM signature and an `AppID`.
- **Warn the player first:** saving replaces the machine's boot title, password or prompt, and its alarm.
- **Check:** scores survive a power cycle. Another game's data is not read as scores.

## 6. Animate the title: done

What `docs/design/title-animation.gif` shows, in `src/logo.c`. The menu answers during the whole animation.

## 7. Release

- Full word lists with a known licence, reviewed by native speakers
- Confetti with hardware sprites: 32 in total, 8 on a line
- A test on a real MSX2
- A licence, and a last search that the name is free

## 8. A version for the MSX1

It has a plan of its own, in phases: [LETRASOL for MSX1](msx1-plan.md). The whole game is done, with night, confetti, music and saved scores, and each release will have its disk. Still to do: a test on a real MSX1.

## Later

A word of the day from the clock chip, a chart of wins by number of guesses, more languages.
