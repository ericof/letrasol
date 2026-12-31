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

// A tile, ready for the screen: two columns of patterns, then three of colours. The
// pattern of the third column never changes.
#define TILE_BYTES (5 * TILE_LINES)

// Sends a tile to the screen now.
void Video_SendTile(const u8* tile, u8 column, u8 y);

// Up to 3 tiles go out together, in the screen's next interrupt. The picture is not
// being drawn then, so no tile is ever seen half done.
void Video_QueueTile(const u8* tile, u8 column, u8 y);
void Video_SendQueue(void); // waits until they are out

// The screen interrupt calls this before anything else.
void Video_Interrupt(void);

// One byte of video memory, and `count` bytes in a row. MSXgl's vdp.h does the same,
// but brings 1 KB that the game does not use.
void Video_Poke(u8 value, u16 at);
u8 Video_Peek(u16 at);
void Video_Write(const u8* from, u16 at, u16 count);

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
// The night's sprites come after these, and the confetti takes the place of all.
enum { SPRITE_CURSOR, SPRITE_KEY_LEFT, SPRITE_KEY_RIGHT, SPRITE_COUNT };

// The shapes in g_Sprites. The first ones are for the sprites above.
enum { SHAPE_STARS = SPRITE_COUNT, SHAPE_CRATERS_LEFT, SHAPE_CRATERS_RIGHT, SHAPE_CONFETTI };

// Sprite `index` with its shape from the enum above. It appears on the line after y.
void Video_ShowSprite(u8 index, u8 x, u8 y, u8 shape, u8 colour);
void Video_ColourSprite(u8 index, u8 colour);
void Video_HideSprite(u8 index);

// Hides every sprite.
void Video_HideSprites(void);


// Shows the cursor sprite in a cell of 24x20, or hides it.
void Video_ShowCursor(u8 column, u8 y);
void Video_HideCursor(void);

// Shows a frame around a key of the on-screen keyboard, or hides it.
void Video_ShowKeyFrame(u8 x, u8 y, u8 width);
void Video_HideKeyFrame(void);
