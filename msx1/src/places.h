// Where things are in memory, after the program and its variables. Fixed, so that
// drawing does not lose time with pointers. tools/check_msx1.py stops the build
// if the program grows into the words.
#pragma once
#include "../../src/platform.h"

#define KB(n) ((n) * 1024u)

#define PLACE_WORDS ((u8*)0x5000)               // the words of one language
#define WORDS_ROOM  KB(22)
#define PLACE_DAY   (PLACE_WORDS + WORDS_ROOM)  // GAME.DAY, one byte for each strip
#define PLACE_KEYS  (PLACE_DAY + KB(6))         // what the result panel hides: see board.c
#define KEYS_ROOM   (27 * 40)
#define PLACE_NIGHT (PLACE_KEYS + KEYS_ROOM)    // NIGHT.TAB
#define NIGHT_ROOM  512
// Then the stack, up to the kernel of boot/loader.asm at D200h.

// Files pass through here on their way to somewhere else. The disk's ROM can only
// write above 8000h.
#define PLACE_BUFFER PLACE_DAY
#define BUFFER_ROOM  KB(6)
