// The 5x6 board and the keyboard under it.
#pragma once
#include "platform.h"
#include "rules.h"

// `letter` is ignored for TILE_EMPTY.
void Board_DrawTile(u8 x, u8 y, u8 letter, u8 tile);

void Board_DrawCell(u8 row, u8 column, u8 letter, u8 tile);
void Board_DrawEmpty(void);
void Board_DrawKeys(u8 language, const u8* marks);

// A message in place of a row, and the row as it was typed: the first
// `length` letters, then empty tiles.
void Board_ShowMessage(u8 row, const u8* text);
void Board_DrawTyped(u8 row, const u8* letters, u8 length);

// Shows a scored guess, one letter at a time.
void Board_Reveal(u8 row, const u8* letters, const u8* marks);

// Draws a frame around the winning row.
void Board_Outline(u8 row);
