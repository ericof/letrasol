#include "video.h"
#include "memory.h"
#include "vdp.h"

#define CANVAS_COLUMNS 26 // the widest text
#define BIG_ROWS       14
#define BIG_TOP        3 // blank lines above a letter in g_Letters

// Text is put together here, a column after another, before it goes to the screen.
static u8 s_Canvas[CANVAS_COLUMNS * BIG_ROWS];

void Video_Initialize(void)
{
	VDP_SetMode(VDP_MODE_SCREEN2);
	Video_Show(FALSE);
	VDP_SetColor(COLOUR_BLACK);
	VDP_SetSpriteTables(VIDEO_SHAPES, VIDEO_SPRITES);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);
	VDP_LoadSpritePattern(g_Sprites, 0, 4 * SPRITE_COUNT);
	Video_HideCursor();
	Video_HideKeyFrame();
	VDP_DisableSpritesFrom(SPRITE_COUNT);
	for (u16 i = 0; i < 768; ++i)
		VDP_Poke_16K((u8)i, VIDEO_NAMES + i);
}

void Video_Show(bool on)
{
	VDP_EnableDisplay(on);
}

void Video_Wait(u8 frames)
{
	u16 start = g_JIFFY;
	while (g_JIFFY - start < frames)
		Halt();
}

// Lines follow each other in video memory only inside a character, so a column
// goes out in runs of up to 8.
void Video_WriteColumn(const u8* data, u16 table, u8 column, u8 y, u8 lines)
{
	u16 to = table + STRIP(column, y);
	u8 run = 8 - (y & 7);
	while (lines)
	{
		if (run > lines)
			run = lines;
		VDP_WriteVRAM_16K(data, to, run);
		data += run;
		lines -= run;
		to = (to & 0xFFF8) + 256; // the top of the character below
		run = 8;
	}
}

void Video_Fill(u16 table, u8 column, u8 y, u8 columns, u8 lines, u8 value)
{
	for (; columns; --columns, ++column)
	{
		u16 to = table + STRIP(column, y);
		u8 left = lines, run = 8 - (y & 7);
		while (left)
		{
			if (run > left)
				run = left;
			VDP_FillVRAM_16K(value, to, run);
			left -= run;
			to = (to & 0xFFF8) + 256;
			run = 8;
		}
	}
}

// Adds a line of up to 16 dots, the first in the highest bit, to the canvas.
static void AddDots(u8* to, u16 dots, u8 shift, u8 rows)
{
	to[0] |= (u8)(dots >> 8) >> shift;
	to[rows] |= (u8)(dots >> shift);
	if (shift)
		to[(u8)(rows + rows)] |= (u8)((u8)dots << (8 - shift));
}

// Sends the canvas to the screen: from the column of x, `width` pixels.
static void ShowCanvas(u8 x, u8 y, u8 width, u8 rows, const u8* colours)
{
	u8 column = x >> 3;
	u8 columns = (u8)((x & 7) + width + 7) >> 3;
	const u8* from = s_Canvas;
	for (; columns; --columns, ++column)
	{
		Video_WriteColumn(from, VIDEO_PATTERNS, column, y, rows);
		Video_WriteColumn(colours, VIDEO_COLOURS, column, y, rows);
		from += rows;
	}
}

void Video_TextOn(u8 x, u8 y, const u8* glyphs, u8 colours)
{
	u8 lines[SMALL_ROWS];
	u8 at = x & 7;
	Mem_Set(0, s_Canvas, sizeof(s_Canvas));
	Mem_Set(colours, lines, SMALL_ROWS);
	for (; *glyphs != GLYPH_END; ++glyphs, at += SMALL_W)
	{
		if (*glyphs == GLYPH_SPACE)
			continue;
		const u8* dots = g_Font + *glyphs * (u16)SMALL_ROWS;
		u8* to = s_Canvas + (at >> 3) * (u16)SMALL_ROWS;
		for (u8 row = 0; row < SMALL_ROWS; ++row)
			AddDots(to++, (u16)*dots++ << 8, at & 7, SMALL_ROWS);
	}
	ShowCanvas(x, y - 3, at - (x & 7), SMALL_ROWS, lines);
}

void Video_BigText(u8 x, u8 y, const u8* glyphs, const u8* inks)
{
	u8 colours[BIG_ROWS];
	u8 at = x & 7;
	Mem_Set(0, s_Canvas, sizeof(s_Canvas));
	for (u8 row = 0; row < BIG_ROWS; ++row)
		colours[row] = ON_BLACK(inks[row]);
	for (; *glyphs != GLYPH_END; ++glyphs, at += BIG_W)
	{
		if (*glyphs == GLYPH_SPACE)
			continue;
		// In a tile, the letter has 2 dots in the first column and 8 in the next.
		const u8* left = g_Letters + *glyphs * (u16)(2 * TILE_LINES) + BIG_TOP;
		const u8* right = left + TILE_LINES;
		u8* to = s_Canvas + (at >> 3) * (u16)BIG_ROWS;
		for (u8 row = 0; row < BIG_ROWS; ++row)
			AddDots(to++, (u16)(*left++ & 3) << 14 | (u16)*right++ << 6, at & 7, BIG_ROWS);
	}
	ShowCanvas(x, y, at - (x & 7), BIG_ROWS, colours);
}

u8 Video_TextLength(const u8* glyphs)
{
	u8 length = 0;
	while (glyphs[length] != GLYPH_END)
		++length;
	return length;
}

void Video_ShowCursor(u8 column, u8 y)
{
	VDP_SetSpriteSM1(SPRITE_CURSOR, column << 3, y - 1, SPRITE_CURSOR * 4, COLOUR_CYAN);
}

void Video_HideCursor(void)
{
	VDP_HideSprite(SPRITE_CURSOR);
}

void Video_ShowKeyFrame(u8 x, u8 y, u8 width)
{
	// The frame is a line above the key and one below. Sprites show a line late.
	VDP_SetSpriteSM1(SPRITE_KEY_LEFT, x, y - 2, SPRITE_KEY_LEFT * 4, COLOUR_RED);
	VDP_SetSpriteSM1(SPRITE_KEY_RIGHT, x + width - 16, y - 2, SPRITE_KEY_RIGHT * 4, COLOUR_RED);
}

void Video_HideKeyFrame(void)
{
	VDP_HideSprite(SPRITE_KEY_LEFT);
	VDP_HideSprite(SPRITE_KEY_RIGHT);
}
