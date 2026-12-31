// The keyboard, read through the BIOS so that every MSX layout works.
#pragma once
#include "platform.h"

// 0 to 26 is a letter, in the order of tools/words.py. The rest:
enum { CONTROL_NONE = 0x80, CONTROL_ENTER, CONTROL_DELETE, CONTROL_UP, CONTROL_DOWN, CONTROL_LEFT, CONTROL_RIGHT, CONTROL_ESCAPE, CONTROL_DIGIT_1, CONTROL_DIGIT_2, CONTROL_DIGIT_3, CONTROL_ABOUT, CONTROL_PRESS };

#define CONTROL_IS_LETTER(c) ((c) < CONTROL_NONE)

// Call once, before anything else.
void Controls_Initialize(void);

// Returns CONTROL_NONE when nothing was typed. A key held down counts once.
// F1 turns the music on and off, on any screen that reads the keys. F2 gives
// CONTROL_ABOUT.
u8 Controls_Read(void);

// Watches for key presses without taking a character. The screen interrupt
// calls it every frame, so a quick tap counts even while the game is busy.
void Controls_Poll(void);

// In the MSX1 version only, the space bar gives CONTROL_PRESS: the key under the
// cursor of the on-screen keyboard.

// For the MSX1 version, after a time without Controls_Poll: what was typed
// meanwhile counts.
void Controls_CatchUp(void);
