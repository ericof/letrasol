// SCREEN 5 drawing. Video memory holds four pages of 256x256 pixels:
//   0  what is on the screen      1  clean game background
//   2  the atlas: tiles and fonts 3  the title's flipping letters
#pragma once
#include "platform.h"

enum { PAGE_SCREEN, PAGE_BACKGROUND, PAGE_ATLAS, PAGE_LOGO };

#define SCREEN_LINES 212

extern const u8 g_PaletteDay[], g_PaletteNight[];

void Video_Initialize(void);

// Waits for `frames` video frames (1/60 or 1/50 of a second), watching the keys.
void Video_Wait(u8 frames);

// Copies up to 64 lines, which is one ROM segment, to a page.
void Video_LoadLines(u8 segment, u8 page, u8 y, u8 lines);

// Moves the palette from one to another in 7 steps.
void Video_Fade(const u8* from, const u8* to);

// Sets the palette `step` sevenths of the way from one to another.
void Video_Blend(const u8* from, const u8* to, u8 step);

// Puts back the background. `x` and `w` must be even.
void Video_Restore(u8 x, u8 y, u16 w, u8 h);

// Copies a piece of a page to the screen. `from_x`, `x` and `w` must be even.
void Video_Copy(u8 page, u8 from_x, u8 from_y, u8 x, u8 y, u8 w, u8 h);

void Video_Fill(u8 x, u8 y, u8 w, u8 h, u8 colour);
void Video_Box(u8 x, u8 y, u8 w, u8 h, u8 fill, u8 edge);

// Copies a piece of the atlas. Its colour 0 is see-through.
void Video_Stamp(u8 from_x, u8 from_y, u8 x, u8 y, u8 w, u8 h);

// Text is a list of glyphs (see gen/atlas.h). Both return the x after the text.
u8 Video_Text(u8 x, u8 y, const u8* glyphs, u8 ink);
u8 Video_BigText(u8 x, u8 y, const u8* glyphs);
u8 Video_TextLength(const u8* glyphs);
