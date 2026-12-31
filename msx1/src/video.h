// SCREEN 2. Every character on the screen is different, so it works like a
// bitmap: 6144 bytes of patterns and 6144 of colours. A strip of 8x1 pixels has
// one byte in each: which pixels are ink, and ink << 4 | paper.
//
// A column is 8 pixels wide, and y counts lines.
#pragma once
#include "../../src/platform.h"
#include "../gen/tables.h"

#define VIDEO_PATTERNS    0x0000
#define VIDEO_NAMES       0x1800
#define VIDEO_SPRITES     0x1B00
#define VIDEO_COLOURS     0x2000
#define VIDEO_SHAPES      0x3800
#define VIDEO_SCREEN_SIZE 6144
#define SCREEN_LINES      192

#define ON_BLACK(ink) ((u8)((ink) << 4 | COLOUR_BLACK))
#define ONLY(colour)  ((u8)((colour) << 4 | (colour)))

// Where a strip is in either table, and in GAME.DAY.
#define STRIP(column, y) ((u16)((u16)((u8)(y) >> 3) << 8 | (u8)((column) << 3) | ((y) & 7)))

// Leaves the screen off.
void Video_Initialize(void);

void Video_Show(bool on);

// Waits for `frames` video frames (1/60 or 1/50 of a second).
void Video_Wait(u8 frames);

// Writes `lines` bytes down a column of VIDEO_PATTERNS or VIDEO_COLOURS.
void Video_WriteColumn(const u8* data, u16 table, u8 column, u8 y, u8 lines);

// Writes the same byte in a rectangle of a table.
void Video_Fill(u16 table, u8 column, u8 y, u8 columns, u8 lines, u8 value);

// Text is a list of glyphs (see gen/tables.h). It clears every strip it touches, from 3 lines above y to 7 below it.
// `colours` is ink << 4 | paper.
void Video_TextOn(u8 x, u8 y, const u8* glyphs, u8 colours);
#define Video_Text(x, y, glyphs, ink) Video_TextOn(x, y, glyphs, ON_BLACK(ink))

// 10x14 letters, 12 pixels apart. `inks` has a colour for each line.
void Video_BigText(u8 x, u8 y, const u8* glyphs, const u8* inks);

u8 Video_TextLength(const u8* glyphs);

// The sprites, from the front to the back.
enum { SPRITE_CURSOR, SPRITE_KEY_LEFT, SPRITE_KEY_RIGHT, SPRITE_COUNT };

// Shows the cursor sprite in a cell of 24x20, or hides it.
void Video_ShowCursor(u8 column, u8 y);
void Video_HideCursor(void);

// Shows a frame around a key of the on-screen keyboard, or hides it.
void Video_ShowKeyFrame(u8 x, u8 y, u8 width);
void Video_HideKeyFrame(void);
