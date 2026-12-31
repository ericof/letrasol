// Where things are in memory, after the program and its variables. Fixed, so that
// drawing does not lose time with pointers. tools/check_msx1.py stops the build
// if the program grows into the words.
#pragma once
#include "disk.h"

#define KB(n) ((n) * 1024u)

// The program is below 4000h, where the disk's ROM never hides it: the interrupt
// needs it at any moment.
#define PLACE_WORDS ((u8*)0x3D00)               // the words of one language
#define WORDS_ROOM  KB(22)
#define PLACE_DAY   (PLACE_WORDS + WORDS_ROOM)  // GAME.DAY, one byte for each strip
#define PLACE_KEYS  (PLACE_DAY + KB(6))         // what the result panel hides: see board.c
#define KEYS_ROOM   (27 * 40)
#define PLACE_REST  (PLACE_KEYS + KEYS_ROOM)    // for the night tables, music and effects
#define REST_ROOM   (512 + KB(4))

// What MSX-DOS must leave free.
#define MEMORY_NEEDED ((u16)(PLACE_REST + REST_ROOM + DISK_RESERVED))
