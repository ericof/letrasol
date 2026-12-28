# Changes

<!-- towncrier release notes start -->
## 20261228.1 (2026-12-28)

### Project

#### Feature

- Added Python tools that build the artwork, texts and word lists into `gen/`, and check that the finished ROM has every file. @ericof
- Added a keyboard on the screen that shows the best mark of each letter, with an Ñ key in Spanish. It only shows the marks: letters are typed on the MSX keyboard. @ericof
- Added an animated title screen: two letters flip to green, SOL glows, night falls as every letter turns grey, and day comes back, while the menu keeps answering. Under the languages, F1 turns the music off and on, and F2 opens an About page with how to play, the credits and the version, which is the release date: 20261228.1. The arrow keys reach both buttons too. @ericof
- Added music: a theme from each of Vivaldi's Four Seasons, each answered by a second phrase in its spirit, played as a violin over a piano, with the sound effects on top. F1 turns it off and on, and it keeps the same tempo at 50 and 60 Hz. @ericof
- Added scoring that marks each letter as in the right place, in the wrong place or absent, and handles repeated letters correctly. @ericof
- Added sound effects for typing, revealing a letter, an unknown word, a win and a loss. They are drawn in a file MSXDEVStudio's effects editor opens, `data/effects.sfx.json`. @ericof
- Added starter word lists with 116 answers in English, 136 in Portuguese and 129 in Spanish. The game accepts any five letters as a guess until a full list is added as `accepted.txt`. @ericof
- Added the game: guess a five-letter word in six tries, in English, Portuguese or Spanish, with a title screen to choose the language. It runs on an MSX2 in SCREEN 5, from a 512 KB ASCII-8 cartridge. @ericof
- Added the number of wins and the current streak to the win screen. They are kept while the machine is on. @ericof
- Added typing that works with any MSX keyboard layout: accented keys type the plain letter, Ñ is a letter of its own, a key held down types its letter once, and a quick tap is never lost. @ericof
- Added win and lose screens. A loss shows the answer and turns the scenery from sunset to night. @ericof

#### Internal

- Added a uv virtual environment, `make format` and `make lint` for the Python code, towncrier news fragments, and CI that lints, tests, checks the changelog and builds the ROM. `make release` cuts a release with repoplone, and pushing its tag publishes the ROM as a GitHub release. A GitHub Pages site lets anyone play each release, and the latest build of main, in WebMSX. @ericof
