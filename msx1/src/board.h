// The 5x6 board, the keyboard under it, and the panel that takes its place.
//
// A cell is 24 pixels wide, three strips. The tile covers 22 of them, and the
// letter 10, so that no strip needs three colours: the first two have tile and
// letter, the third tile and sky. A pattern bit is 1 for the letter or the sky.
#pragma once
#include "../../src/platform.h"
#include "../../src/rules.h"

// Call once the game's picture is in video memory, with its patterns still at
// `patterns` in memory. Board_Reset then draws the keyboard of the language.
void Board_Initialize(u8 language, const u8* patterns);

// Makes the screen as it was when the picture was loaded.
void Board_Reset(void);

// Draws a cell. `letter` is ignored for TILE_EMPTY.
void Board_DrawCell(u8 row, u8 column, u8 letter, u8 tile);
void Board_ShowCursor(u8 row, u8 column);

// A message in place of a row, and the row as it was typed: the first
// `length` letters, then empty tiles.
void Board_ShowMessage(u8 row, const u8* text);
void Board_DrawTyped(u8 row, const u8* letters, u8 length);

// Flips the tiles of a scored guess, one after the other.
void Board_Reveal(u8 row, const u8* letters, const u8* marks);

// The cursor on the on-screen keyboard. It appears with the first direction.
void Board_MoveKey(u8 direction); // CONTROL_UP...
void Board_HideKey(void);

// The control of the key under the cursor: a letter, CONTROL_ENTER or
// CONTROL_DELETE. CONTROL_NONE while there is no cursor.
u8 Board_Key(void);

// Colours the keys of a guess.
void Board_MarkKeys(const u8* guess, const u8* keys);

// Draws a frame around the winning row.
void Board_Outline(u8 row);

// The panel for the result, over the keyboard. `columns` is 26 or 27.
void Board_ShowPanel(u8 columns, u8 colour);

// A row of green tiles in the panel.
void Board_ShowAnswer(const u8* letters);
