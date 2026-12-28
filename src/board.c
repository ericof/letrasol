#include "board.h"
#include "sound.h"
#include "video.h"
#include "../gen/atlas.h"
#include "../gen/text.h"

#define BOARD_X 74
#define BOARD_Y 24
#define PITCH   22
#define KEYS_X  28
#define KEYS_Y  162
#define KEY_PITCH_X 20
#define KEY_PITCH_Y 16
#define ENTER_W 28

// Letters by number: A=0 ... N=13, Ñ=14, O=15 ... Z=26.
#define L(c) (((c) - 'A') + ((c) > 'N' ? 1 : 0))
static const u8 s_Row1[] = { L('Q'), L('W'), L('E'), L('R'), L('T'), L('Y'), L('U'), L('I'), L('O'), L('P'), GLYPH_END };
static const u8 s_Row2[] = { L('A'), L('S'), L('D'), L('F'), L('G'), L('H'), L('J'), L('K'), L('L'), GLYPH_END };
static const u8 s_Row2Spanish[] = { L('A'), L('S'), L('D'), L('F'), L('G'), L('H'), L('J'), L('K'), L('L'), LETTER_N_TILDE, GLYPH_END };
static const u8 s_Row3[] = { L('Z'), L('X'), L('C'), L('V'), L('B'), L('N'), L('M'), GLYPH_END };
static const u8 s_Enter[] = { L('O'), L('K'), GLYPH_END };
static const u8 s_Delete[] = { L('D'), L('E'), L('L'), GLYPH_END };

void Board_DrawTile(u8 x, u8 y, u8 letter, u8 tile)
{
	Video_Stamp(tile * ATLAS_TILE, 0, x, y, ATLAS_TILE, ATLAS_TILE);
	if (tile != TILE_EMPTY)
	{
		u8 glyph[2] = { letter, GLYPH_END };
		Video_BigText(x + 5, y + 3, glyph);
	}
}

void Board_DrawCell(u8 row, u8 column, u8 letter, u8 tile)
{
	Board_DrawTile(BOARD_X + column * PITCH, BOARD_Y + row * PITCH, letter, tile);
}

void Board_DrawEmpty(void)
{
	for (u8 row = 0; row < MAX_GUESSES; ++row)
		for (u8 column = 0; column < WORD_LENGTH; ++column)
			Board_DrawCell(row, column, 0, TILE_EMPTY);
}

static void DrawKeyRow(u8 x, u8 y, const u8* letters, const u8* marks)
{
	for (; *letters != GLYPH_END; ++letters)
	{
		u8 mark = marks[*letters]; // the atlas has the keys in the order of the marks
		u8 ink = (mark == MARK_NONE) ? INK_DARK : (mark == MARK_ABSENT) ? INK_GREY : INK_WHITE;
		u8 glyph[2] = { *letters, GLYPH_END };
		Video_Stamp(ATLAS_KEYS_X + mark * ATLAS_KEY_W, 0, x, y, ATLAS_KEY_W, ATLAS_KEY_H);
		Video_Text(x + 6, y + 4, glyph, ink);
		x += KEY_PITCH_X;
	}
}

void Board_DrawKeys(u8 language, const u8* marks)
{
	u8 y = KEYS_Y;
	DrawKeyRow(KEYS_X, y, s_Row1, marks);
	y += KEY_PITCH_Y;
	if (language == LANG_ES)
		DrawKeyRow(KEYS_X, y, s_Row2Spanish, marks);
	else
		DrawKeyRow(KEYS_X + 10, y, s_Row2, marks);
	y += KEY_PITCH_Y;
	Video_Stamp(ATLAS_WIDE_KEY_X, 0, KEYS_X, y, ENTER_W, ATLAS_KEY_H);
	Video_Text(KEYS_X + 8, y + 4, s_Enter, INK_DARK);
	DrawKeyRow(KEYS_X + 30, y, s_Row3, marks);
	Video_Stamp(ATLAS_WIDE_KEY_X, 0, (u8)(KEYS_X + 170), y, ENTER_W, ATLAS_KEY_H);
	Video_Text((u8)(KEYS_X + 175), y + 4, s_Delete, INK_DARK);
}

#define ROW_W (WORD_LENGTH * PITCH - 2)

void Board_ShowMessage(u8 row, const u8* text)
{
	u8 y = BOARD_Y + row * PITCH;
	Video_Box(BOARD_X, y, ROW_W, ATLAS_TILE, COLOUR_PANEL, COLOUR_YELLOW);
	Video_Text(BOARD_X + (ROW_W - Video_TextLength(text) * ATLAS_SMALL_W) / 2, y + 7, text, INK_WHITE);
}

void Board_DrawTyped(u8 row, const u8* letters, u8 length)
{
	Video_Restore(BOARD_X, BOARD_Y + row * PITCH, ROW_W, ATLAS_TILE); // the gaps between tiles
	for (u8 i = 0; i < WORD_LENGTH; ++i)
		Board_DrawCell(row, i, letters[i], (i < length) ? TILE_TYPED : TILE_EMPTY);
}

void Board_Reveal(u8 row, const u8* letters, const u8* marks)
{
	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		Sound_Play(SFX_FLIP);
		Board_DrawCell(row, i, letters[i], TILE_TYPED + marks[i]);
		Video_Wait(10);
	}
}

void Board_Outline(u8 row)
{
	u8 y = BOARD_Y + row * PITCH - 2;
	Video_Fill(BOARD_X - 2, y, 112, 1, COLOUR_WHITE);
	Video_Fill(BOARD_X - 2, y + 23, 112, 1, COLOUR_WHITE);
	Video_Fill(BOARD_X - 3, y + 1, 1, 22, COLOUR_WHITE);
	Video_Fill((u8)(BOARD_X + 110), y + 1, 1, 22, COLOUR_WHITE);
}
