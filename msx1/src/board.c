#include "board.h"
#include "memory.h"
#include "places.h"
#include "sound.h"
#include "system.h"
#include "video.h"
#include "../gen/text.h"
#include "../../src/controls.h"

#define ROW_PITCH   22
#define CELL        3 // columns
#define ROW_COLUMNS (WORD_LENGTH * CELL)
#define ROW_Y(row)  ((u8)(BOARD_Y + (row) * ROW_PITCH))

// The sky at the right of a tile. It is wider on the lines with round corners.
#define GAP        0x03
#define CORNER_GAP 0x07
#define CORNER     0x80

#define PANEL_COLUMN  3
#define PANEL_Y       152
#define PANEL_LINES   40
#define PANEL_COLUMNS 27
#define ANSWER_COLUMN 14
#define ANSWER_Y      155

// Every static variable is set in Board_Initialize: RAM holds junk at power-on.
static u8 s_Colour[PANEL_LINES];
static u8 s_Tiles[3][TILE_BYTES]; // while they flip, up to 3 at a time
static u8* s_To; // for Squash
static u8 s_RowsUsed;
static u8 s_Outlined; // the row with a frame, or NO_ROW
static bool s_KeysChanged; // or hidden by the panel
#define NO_ROW 0xFF

//-----------------------------------------------------------------------------
// Tiles
//-----------------------------------------------------------------------------

// s_To[n] = glyph[lines[n]] for 20 lines. In assembly because it runs twice
// for each tile, and a row has to flip in 38 frames.
static void Squash(const u8* glyph, const u8* lines) __NAKED
{
	glyph; // HL
	lines; // DE
	__asm
		ld		bc, (_s_To)
		exx
		ld		b, #20
	squash_loop:
		exx
		push	hl
		ld		a, (de)
		inc		de
		add		a, l
		ld		l, a
		adc		a, h
		sub		a, l
		ld		h, a
		ld		a, (hl)
		ld		(bc), a
		inc		bc
		pop		hl
		exx
		djnz	squash_loop
		ret
	__endasm;
}

// Prepares a tile at one height, over a black cell. Everything about the shape is
// looked up: see flip_tables in tools/build_msx1.py.
//
// GAME.DAY has the colour of the sky at a tile's edge in the high half of a byte,
// and 0 in the low half, where the tile's colour goes. The panel has no sky.
static void PrepareTile(u8* to, u8 column, u8 y, u8 letter, u8 tile, u8 height, bool in_panel)
{
	const u8* lines = g_FlipLine + height * TILE_LINES;
	const u8* colours = g_FlipColour + (tile * 4 + height) * (u16)TILE_LINES;
	const u8* glyph = g_Letters + letter * (u16)(2 * TILE_LINES);
	const u8* sky = PLACE_DAY + STRIP(column, y);

	// The patterns: a little of the letter with the sky in two corners, then the rest.
	s_To = to;
	Squash(glyph, lines);
	to[0] = to[TILE_LINES - 1] = CORNER;
	to += TILE_LINES;
	s_To = to;
	Squash(glyph + TILE_LINES, lines);
	to += TILE_LINES;

	// The colours of the first strip, and of the second.
	Mem_Copy(colours, to, TILE_LINES);
	u8 first = ONLY(COLOUR_BLACK) & 0xF0, last = first;
	if (!in_panel)
	{
		first = *sky;
		last = PLACE_DAY[STRIP(column, y + TILE_LINES - 1)];
	}
	to[0] = first | (colours[0] & 0x0F);
	to[TILE_LINES - 1] = last | (colours[TILE_LINES - 1] & 0x0F);
	to += TILE_LINES;
	Mem_Copy(colours, to, TILE_LINES);
	to += TILE_LINES;

	// The third.
	if (in_panel)
	{
		for (u8 i = TILE_LINES; i; --i)
			*to++ = (COLOUR_BLACK << 4) | (*colours++ & 0x0F);
		return;
	}
	u8 inside = y & 7;
	sky += 2 * 8;
	for (u8 i = TILE_LINES; i; --i)
	{
		*to++ = *sky++ | (*colours++ & 0x0F);
		if (++inside == 8)
		{
			inside = 0;
			sky += 256 - 8; // the same column, one character down
		}
	}
}

static void DrawTile(u8 column, u8 y, u8 letter, u8 tile, bool in_panel)
{
	PrepareTile(s_Tiles[0], column, y, letter, tile, HEIGHT_20, in_panel);
	Video_SendTile(s_Tiles[0], column, y);
}

// The pattern of a cell's third strip, where something else was drawn.
static void DrawGap(u8 column, u8 y)
{
	column += CELL - 1;
	Video_Fill(VIDEO_PATTERNS, column, y, 1, TILE_LINES, GAP);
	Video_Fill(VIDEO_PATTERNS, column, y, 1, 1, CORNER_GAP);
	Video_Fill(VIDEO_PATTERNS, column, y + TILE_LINES - 1, 1, 1, CORNER_GAP);
}

void Board_DrawCell(u8 row, u8 column, u8 letter, u8 tile)
{
	if (tile == TILE_EMPTY)
		letter = GLYPH_BLANK;
	if (row >= s_RowsUsed)
		s_RowsUsed = row + 1;
	DrawTile(BOARD_COLUMN + column * CELL, ROW_Y(row), letter, tile, FALSE);
}

void Board_ShowCursor(u8 row, u8 column)
{
	if (column < WORD_LENGTH)
		Video_ShowCursor(BOARD_COLUMN + column * CELL, ROW_Y(row));
	else
		Video_HideCursor();
}

void Board_ShowMessage(u8 row, const u8* text)
{
	u8 y = ROW_Y(row);
	Video_HideCursor();
	Video_Fill(VIDEO_COLOURS, BOARD_COLUMN, y, ROW_COLUMNS, TILE_LINES, ONLY(COLOUR_BLACK));
	Video_Fill(VIDEO_PATTERNS, BOARD_COLUMN, y, ROW_COLUMNS, TILE_LINES, 0);
	Video_Fill(VIDEO_COLOURS, BOARD_COLUMN, y, ROW_COLUMNS, 1, ONLY(COLOUR_DYELLOW));
	Video_Fill(VIDEO_COLOURS, BOARD_COLUMN, y + TILE_LINES - 1, ROW_COLUMNS, 1, ONLY(COLOUR_DYELLOW));
	u8 width = Video_TextLength(text) * SMALL_W;
	Video_Text(BOARD_COLUMN * 8 + (ROW_COLUMNS * 8 - width) / 2, y + 7, text, COLOUR_WHITE);
}

void Board_DrawTyped(u8 row, const u8* letters, u8 length)
{
	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		DrawGap(BOARD_COLUMN + i * CELL, ROW_Y(row));
		Board_DrawCell(row, i, letters[i], (i < length) ? TILE_TYPED : TILE_EMPTY);
	}
}

// The heights of a flip. The colour changes at the thinnest point.
static const u8 s_Flip[] = { HEIGHT_14, HEIGHT_8, HEIGHT_2, HEIGHT_2, HEIGHT_8, HEIGHT_14, HEIGHT_20 };
#define FLIP_STEPS  7
#define FLIP_TURN   3 // the step with the new colour
#define FLIP_DELAY  3 // steps between one tile and the next
#define STEP_FRAMES 2

void Board_Reveal(u8 row, const u8* letters, const u8* marks)
{
	// A steady beat: wait for a moment, not for a time after the work is done. The
	// tiles are ready before it, and go out in the interrupt.
	u16 next = g_JIFFY;
	u8 y = ROW_Y(row);
	for (u8 step = 0; step < FLIP_STEPS + FLIP_DELAY * (WORD_LENGTH - 1); ++step)
	{
		u8 own = step; // wraps to a large number before a tile's turn
		u8 column = BOARD_COLUMN;
		u8* to = s_Tiles[0];
		for (u8 i = 0; i < WORD_LENGTH; ++i)
		{
			if (own < FLIP_STEPS)
			{
				if (own == 0)
					Sound_Play(SFX_FLIP);
				PrepareTile(to, column, y, letters[i], own < FLIP_TURN ? TILE_TYPED : TILE_TYPED + marks[i], s_Flip[own], FALSE);
				Video_QueueTile(to, column, y);
				to += TILE_BYTES;
			}
			own -= FLIP_DELAY;
			column += CELL;
		}
		next += STEP_FRAMES;
		while ((i16)(next - g_JIFFY) > 1)
			Halt();
		Video_SendQueue();
	}
}

//-----------------------------------------------------------------------------
// The frame of the winning row
//-----------------------------------------------------------------------------

// It goes over the scenery: a line above the row and one below it, and two
// pixels at each side. What was there is kept, to put it back.
#define FRAME_LINES (ROW_PITCH + 2)
static u8 s_Left[FRAME_LINES], s_Above[ROW_COLUMNS], s_Below[ROW_COLUMNS];
static u8 s_Right[2];

// The colours of scenery, from the picture. A paper that stays, under white ink.
#define DAY(column, y) (PLACE_DAY[STRIP(column, y)])

static void PutBack(u8 pattern, u8 column, u8 y)
{
	u16 at = STRIP(column, y);
	Video_Poke(pattern, VIDEO_PATTERNS + at);
	Video_Poke(PLACE_DAY[at], VIDEO_COLOURS + at);
}

static void WhiteAtRight(u8 column, u8 y)
{
	u16 at = STRIP(column, y);
	Video_Poke(GAP, VIDEO_PATTERNS + at);
	Video_Poke((COLOUR_WHITE << 4) | (PLACE_DAY[at] & 0x0F), VIDEO_COLOURS + at);
}

void Board_Outline(u8 row)
{
	u8 top = ROW_Y(row) - 2, bottom = top + FRAME_LINES - 1;
	u8 last = BOARD_COLUMN + ROW_COLUMNS - 1;
	s_Outlined = row;
	for (u8 i = 0; i < FRAME_LINES; ++i)
	{
		s_Left[i] = Video_Peek(VIDEO_PATTERNS + STRIP(BOARD_COLUMN - 1, top + i));
		WhiteAtRight(BOARD_COLUMN - 1, top + i);
	}
	for (u8 i = 0; i < ROW_COLUMNS; ++i)
	{
		s_Above[i] = Video_Peek(VIDEO_PATTERNS + STRIP(BOARD_COLUMN + i, top));
		s_Below[i] = Video_Peek(VIDEO_PATTERNS + STRIP(BOARD_COLUMN + i, bottom));
	}
	Video_Fill(VIDEO_COLOURS, BOARD_COLUMN, top, ROW_COLUMNS, 1, ONLY(COLOUR_WHITE));
	Video_Fill(VIDEO_COLOURS, BOARD_COLUMN, bottom, ROW_COLUMNS, 1, ONLY(COLOUR_WHITE));
	s_Right[0] = Video_Peek(VIDEO_PATTERNS + STRIP(last, top + 1));
	s_Right[1] = Video_Peek(VIDEO_PATTERNS + STRIP(last, bottom - 1));
	WhiteAtRight(last, top + 1);
	WhiteAtRight(last, bottom - 1);
	// Beside the last tile, the sky turns white: the tile is green, and stays.
	for (u8 i = 0; i < TILE_LINES; ++i)
	{
		u16 at = VIDEO_COLOURS + STRIP(last, top + 2 + i);
		Video_Poke((COLOUR_WHITE << 4) | (Video_Peek(at) & 0x0F), at);
	}
}

static void RemoveOutline(void)
{
	u8 top = ROW_Y(s_Outlined) - 2, bottom = top + FRAME_LINES - 1;
	u8 last = BOARD_COLUMN + ROW_COLUMNS - 1;
	for (u8 i = 0; i < FRAME_LINES; ++i)
		PutBack(s_Left[i], BOARD_COLUMN - 1, top + i);
	for (u8 i = 0; i < ROW_COLUMNS; ++i)
	{
		PutBack(s_Above[i], BOARD_COLUMN + i, top);
		PutBack(s_Below[i], BOARD_COLUMN + i, bottom);
	}
	PutBack(s_Right[0], last, top + 1);
	PutBack(s_Right[1], last, bottom - 1);
	s_Outlined = NO_ROW;
}

//-----------------------------------------------------------------------------
// Keyboard and panel
//-----------------------------------------------------------------------------

#define KEYS_Y      155
#define KEY_PITCH_Y 12
#define KEY_LINES   11

// Letters by number: A=0 ... N=13, Ñ=14, O=15 ... Z=26.
#define L(c) (((c) - 'A') + ((c) > 'N' ? 1 : 0))
static const u8 s_Row1[] = { L('Q'), L('W'), L('E'), L('R'), L('T'), L('Y'), L('U'), L('I'), L('O'), L('P'), GLYPH_END };
static const u8 s_Row2[] = { L('A'), L('S'), L('D'), L('F'), L('G'), L('H'), L('J'), L('K'), L('L'), GLYPH_END };
static const u8 s_Row2Spanish[] = { L('A'), L('S'), L('D'), L('F'), L('G'), L('H'), L('J'), L('K'), L('L'), LETTER_N_TILDE, GLYPH_END };
static const u8 s_Row3[] = { L('Z'), L('X'), L('C'), L('V'), L('B'), L('N'), L('M'), GLYPH_END };
#define KEY_ROWS 3
static const u8* s_Rows[KEY_ROWS];
static u8 s_RowColumn[KEY_ROWS]; // of the first letter
#define OK_COLUMN     6 // both keys are in the last row, 3 columns wide
#define DELETE_COLUMN 23

// The key under the cursor. In the last row, 0 is OK and the last one is DEL.
#define NO_KEY 0xFF
static u8 s_KeyRow, s_Key;

// In the picture, a key is white and its letter black, so most colours need one
// byte for each strip. An unused letter is the other way round, and drawn again.
static void ColourKey(u8 letter, u8 mark)
{
	for (u8 row = 0; row < 3; ++row)
	{
		u8 column = s_RowColumn[row];
		for (const u8* key = s_Rows[row]; *key != GLYPH_END; ++key, column += 2)
		{
			if (*key != letter)
				continue;
			u8 y = KEYS_Y + row * KEY_PITCH_Y;
			if (mark == MARK_ABSENT)
			{
				u8 glyph[2] = { letter, GLYPH_END };
				Video_Fill(VIDEO_PATTERNS, column, y, 2, KEY_LINES, 0);
				Video_Text((column << 3) + 5, y + 2, glyph, COLOUR_BLUE);
			}
			else
				Video_Fill(VIDEO_COLOURS, column, y, 2, KEY_LINES, mark == MARK_CORRECT ? ON_BLACK(COLOUR_GREEN) : ON_BLACK(COLOUR_DYELLOW));
			return;
		}
	}
}

void Board_MarkKeys(const u8* guess, const u8* keys)
{
	s_KeysChanged = TRUE;
	for (u8 i = 0; i < WORD_LENGTH; ++i)
		ColourKey(guess[i], keys[guess[i]]);
}

void Board_ShowPanel(u8 columns, u8 colour)
{
	u8 last = PANEL_COLUMN + columns - 1;
	s_KeysChanged = TRUE;
	Video_Fill(VIDEO_COLOURS, PANEL_COLUMN, PANEL_Y, columns, PANEL_LINES, ONLY(COLOUR_BLACK));
	Video_Fill(VIDEO_PATTERNS, PANEL_COLUMN, PANEL_Y, columns, PANEL_LINES, 0);
	Video_Fill(VIDEO_PATTERNS, PANEL_COLUMN, PANEL_Y, 1, PANEL_LINES, 0xC0);
	Video_Fill(VIDEO_PATTERNS, last, PANEL_Y, 1, PANEL_LINES, 0x03);
	Video_Fill(VIDEO_COLOURS, PANEL_COLUMN, PANEL_Y, 1, PANEL_LINES, ON_BLACK(colour));
	Video_Fill(VIDEO_COLOURS, last, PANEL_Y, 1, PANEL_LINES, ON_BLACK(colour));
	Video_Fill(VIDEO_COLOURS, PANEL_COLUMN, PANEL_Y, columns, 1, (u8)ONLY(colour));
	Video_Fill(VIDEO_COLOURS, PANEL_COLUMN, (u8)(PANEL_Y + PANEL_LINES - 1), columns, 1, (u8)ONLY(colour));
}

void Board_ShowAnswer(const u8* letters)
{
	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		u8 column = ANSWER_COLUMN + i * CELL;
		DrawGap(column, ANSWER_Y);
		DrawTile(column, ANSWER_Y, letters[i], TILE_CORRECT, TRUE);
	}
}

// The patterns are the ones kept at PLACE_KEYS. The colours are known: those of
// the scenery are in GAME.DAY, and the rest is the keyboard, white on black.
static void RestoreKeys(void)
{
	const u8* pattern = PLACE_KEYS;
	for (u8 i = 0; i < PANEL_COLUMNS; ++i)
	{
		u8 column = PANEL_COLUMN + i;
		for (u8 line = 0; line < PANEL_LINES; ++line)
		{
			u8 day = PLACE_DAY[STRIP(column, PANEL_Y + line)];
			s_Colour[line] = day ? day : ON_BLACK(COLOUR_WHITE);
		}
		Video_WriteColumn(pattern, VIDEO_PATTERNS, column, PANEL_Y, PANEL_LINES);
		Video_WriteColumn(s_Colour, VIDEO_COLOURS, column, PANEL_Y, PANEL_LINES);
		pattern += PANEL_LINES;
	}
	s_KeysChanged = FALSE;
}

// The picture has the English keyboard. The Spanish one has a longer middle row,
// drawn here over what RestoreKeys puts on the screen.
static void DrawSpanishRow(void)
{
	u8* to = PLACE_KEYS + (OK_COLUMN - PANEL_COLUMN) * PANEL_LINES + (KEYS_Y + KEY_PITCH_Y - PANEL_Y);
	for (const u8* key = s_Row2Spanish; *key != GLYPH_END; ++key, to += 2 * PANEL_LINES)
	{
		// The letter is 5 dots into the key. Its accent begins in the line above.
		const u8* dots = g_Font + *key * (u16)SMALL_ROWS + 1;
		for (u8 line = 0; line < KEY_LINES; ++line)
		{
			u8 letter = (line < SMALL_ROWS - 1) ? *dots++ : 0;
			to[line] = 0x7F & (u8)~(letter >> 5);
			to[line + PANEL_LINES] = 0xFE & (u8)~(letter << 3);
		}
	}
}

//-----------------------------------------------------------------------------
// The cursor on the keyboard
//-----------------------------------------------------------------------------

static u8 KeyCount(u8 row)
{
	u8 count = Video_TextLength(s_Rows[row]);
	return (row == KEY_ROWS - 1) ? count + 2 : count;
}

static u8 KeyColumn(u8 row, u8 key)
{
	if (row == KEY_ROWS - 1)
	{
		if (key == 0)
			return OK_COLUMN;
		--key; // the last one comes out right: DEL follows the letters
	}
	return s_RowColumn[row] + key * 2;
}

static void ShowKey(void)
{
	u8 column = KeyColumn(s_KeyRow, s_Key);
	bool wide = (s_KeyRow == KEY_ROWS - 1) && (column == OK_COLUMN || column == DELETE_COLUMN);
	Video_ShowKeyFrame(column << 3, KEYS_Y + s_KeyRow * KEY_PITCH_Y, wide ? 24 : 16);
}

void Board_HideKey(void)
{
	s_KeyRow = NO_KEY;
	Video_HideKeyFrame();
}

// The key of a row nearest to a column.
static u8 NearestKey(u8 row, u8 column)
{
	u8 best = 0, distance = 0xFF;
	for (u8 key = KeyCount(row); key; )
	{
		--key;
		u8 at = KeyColumn(row, key);
		u8 away = (at > column) ? at - column : column - at;
		if (away < distance)
		{
			distance = away;
			best = key;
		}
	}
	return best;
}

void Board_MoveKey(u8 direction)
{
	if (s_KeyRow == NO_KEY) // it appears in the middle, on G
	{
		s_KeyRow = 1;
		s_Key = 4;
		ShowKey();
		return;
	}
	u8 count = KeyCount(s_KeyRow), column = KeyColumn(s_KeyRow, s_Key);
	switch (direction)
	{
	case CONTROL_LEFT:  s_Key = (s_Key == 0) ? count - 1 : s_Key - 1; break;
	case CONTROL_RIGHT: s_Key = (s_Key == count - 1) ? 0 : s_Key + 1; break;
	case CONTROL_UP:
	case CONTROL_DOWN:
		if (direction == CONTROL_UP)
			s_KeyRow = (s_KeyRow == 0) ? KEY_ROWS - 1 : s_KeyRow - 1;
		else
			s_KeyRow = (s_KeyRow == KEY_ROWS - 1) ? 0 : s_KeyRow + 1;
		s_Key = NearestKey(s_KeyRow, column);
	}
	ShowKey();
}

u8 Board_Key(void)
{
	if (s_KeyRow == NO_KEY)
		return CONTROL_NONE;
	u8 key = s_Key;
	if (s_KeyRow == KEY_ROWS - 1)
	{
		if (key == 0)
			return CONTROL_ENTER;
		if (key == KeyCount(s_KeyRow) - 1)
			return CONTROL_DELETE;
		--key;
	}
	return s_Rows[s_KeyRow][key];
}

//-----------------------------------------------------------------------------

void Board_Initialize(u8 language, const u8* patterns)
{
	bool spanish = (language == LANG_ES);
	s_Rows[0] = s_Row1;
	s_Rows[1] = spanish ? s_Row2Spanish : s_Row2;
	s_Rows[2] = s_Row3;
	s_RowColumn[0] = 6;
	s_RowColumn[1] = spanish ? 6 : 7;
	s_RowColumn[2] = 9;
	u8* to = PLACE_KEYS;
	for (u8 i = 0; i < PANEL_COLUMNS; ++i)
		for (u8 line = 0; line < PANEL_LINES; ++line)
			*to++ = patterns[STRIP(PANEL_COLUMN + i, PANEL_Y + line)];
	s_RowsUsed = 0;
	s_Outlined = NO_ROW;
	s_KeysChanged = spanish;
	if (spanish)
		DrawSpanishRow();
	Board_HideKey();
}

void Board_Reset(void)
{
	Video_HideCursor();
	if (s_KeysChanged)
		RestoreKeys();
	if (s_Outlined != NO_ROW)
		RemoveOutline();
	for (u8 row = 0; row < s_RowsUsed; ++row)
		for (u8 i = 0; i < WORD_LENGTH; ++i)
			DrawTile(BOARD_COLUMN + i * CELL, ROW_Y(row), GLYPH_BLANK, TILE_EMPTY, FALSE);
	s_RowsUsed = 0;
}
