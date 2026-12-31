// LETRASOL on MSX1: does the hard part work?
//
// 1. Tiles flip one after the other, in SCREEN 2, without colour clash.
// 2. Night falls line by line, with no palette, around tiles already played.
//
// It plays by itself and repeats. Everything here is a test, not the game.
#include "msxgl.h"
#include "memory.h"
#include "../gen/scene.h"

#define PATTERN_TABLE 0x0000
#define NAME_TABLE    0x1800
#define SPRITE_TABLE  0x1B00
#define COLOUR_TABLE  0x2000
#define SPRITE_SHAPES 0x3800

#define SCREEN_SIZE 6144
#define BOARD_X     9  // in characters
#define BOARD_Y     19 // in lines
#define ROW_PITCH   22
#define TILE_LINES  20
#define COLUMNS     5

enum { BLACK = 1, GREEN = 2, LIGHT_GREEN = 3, DARK_YELLOW = 10, LIGHT_YELLOW = 11, DARK_GREEN = 12, GREY = 14, WHITE = 15, CYAN = 7 };
enum { TILE_TYPED, TILE_ABSENT, TILE_MISPLACED, TILE_CORRECT };

// Heights of a tile, in the order of export.py: 20, 14, 8 and 2 lines.
enum { HEIGHT_FULL, HEIGHT_14, HEIGHT_8, HEIGHT_2 };

// The stages of a flip. The colour changes at the thinnest point.
static const u8 s_Heights[] = { HEIGHT_14, HEIGHT_8, HEIGHT_2, HEIGHT_2, HEIGHT_8, HEIGHT_14, HEIGHT_FULL };
#define FLIP_STEPS  7
#define FLIP_DELAY  3 // steps between one tile and the next

static const u8 s_Words[4][COLUMNS] =
{
	{ G_L, G_I, G_V, G_R, G_O },
	{ G_C, G_A, G_R, G_T, G_A },
	{ G_G, G_R, G_A, G_M, G_A },
	{ G_P, G_R, G_A, G_T, G_O },
};
static const u8 s_Marks[4][COLUMNS] = // against PRAIA
{
	{ TILE_ABSENT, TILE_MISPLACED, TILE_ABSENT, TILE_MISPLACED, TILE_ABSENT },
	{ TILE_ABSENT, TILE_MISPLACED, TILE_MISPLACED, TILE_ABSENT, TILE_CORRECT },
	{ TILE_ABSENT, TILE_CORRECT, TILE_CORRECT, TILE_ABSENT, TILE_CORRECT },
	{ TILE_CORRECT, TILE_CORRECT, TILE_CORRECT, TILE_ABSENT, TILE_ABSENT },
};

static u8 s_Pattern[TILE_LINES], s_Colour[TILE_LINES];

// Measured in video frames, for `make measure`: 60 full tiles, one row of flips,
// one nightfall. The last two can never be below 38 and 96.
u16 g_Timing[3];

// Where the 8 pixels at a character column and a line live in either table.
static u16 Offset(u8 column, u8 line)
{
	return ((u16)(line >> 3) << 8) | (u8)(column << 3) | (line & 7);
}

static void Wait(u8 frames)
{
	while (frames--)
		Halt();
}

// Writes one 8-pixel column of a tile to a table. Lines are contiguous only
// inside a character, so it goes out in up to four runs.
static void WriteColumn(const u8* data, u16 table, u8 column, u8 y)
{
	u8 left = TILE_LINES;
	u8 run = 8 - (y & 7);
	while (left)
	{
		if (run > left)
			run = left;
		VDP_WriteVRAM_16K(data, table + Offset(column, y), run);
		data += run;
		y += run;
		left -= run;
		run = 8;
	}
}

// s_Pattern[n] = glyph[lines[n]] for 20 lines. Glyphs are aligned to 40 bytes, not
// to 256, so the sum needs 16 bits. In assembly because it runs 40 times a tile.
static void Squash(const u8* glyph, const u8* lines) __NAKED
{
	glyph; // HL
	lines; // DE
	__asm
		ld		bc, #_s_Pattern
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

// Draws a tile at one height, over a black slot. Everything about the shape is
// looked up; see squash_tables in export.py.
//
// The sky shows at the tile's right edge and corners. g_Day holds that sky colour
// in the high nibble with a zero low nibble, so the tile's colour can be added.
static void DrawTile(u8 row, u8 column, u8 letter, u8 kind, u8 height)
{
	const u8* lines = g_SquashLine + height * TILE_LINES;
	const u8* colours = g_SquashColour + (kind * 4 + height) * TILE_LINES;
	const u8* glyph = g_Letters + letter * (2 * TILE_LINES);
	u8 y = BOARD_Y + row * ROW_PITCH;
	u8 x = BOARD_X + column * 3;
	u8 i;

	// Left column: half the letter, and the sky in the two corners.
	Squash(glyph, lines);
	Mem_Copy(colours, s_Colour, TILE_LINES);
	s_Pattern[0] = s_Pattern[TILE_LINES - 1] = 0x80;
	s_Colour[0] = g_Day[Offset(x, y)] | (colours[0] & 0x0F);
	s_Colour[TILE_LINES - 1] = g_Day[Offset(x, y + TILE_LINES - 1)] | (colours[TILE_LINES - 1] & 0x0F);
	WriteColumn(s_Pattern, PATTERN_TABLE, x, y);
	WriteColumn(s_Colour, COLOUR_TABLE, x, y);

	// Middle column: the other half.
	glyph += TILE_LINES;
	Squash(glyph, lines);
	WriteColumn(s_Pattern, PATTERN_TABLE, x + 1, y);
	WriteColumn(colours, COLOUR_TABLE, x + 1, y);

	// Right column: its pattern never changes.
	const u8* sky = g_Day + Offset(x + 2, y);
	u8 inside = y & 7;
	u8* to = s_Colour;
	for (i = TILE_LINES; i; --i)
	{
		*to++ = *sky++ | (*colours++ & 0x0F);
		if (++inside == 8)
		{
			inside = 0;
			sky += 256 - 8; // same column, next row of characters
		}
	}
	WriteColumn(s_Colour, COLOUR_TABLE, x + 2, y);
}

static void TypeWord(u8 row)
{
	for (u8 i = 0; i < COLUMNS; ++i)
	{
		VDP_SetSpriteSM1(0, (BOARD_X + i * 3) * 8, BOARD_Y + row * ROW_PITCH - 1, 8, CYAN);
		Wait(8);
		DrawTile(row, i, s_Words[row][i], TILE_TYPED, HEIGHT_FULL);
	}
	VDP_HideSprite(0);
	Wait(12);
}

static void FlipRow(u8 row)
{
	// A steady beat: wait for a moment, not for a time after the work is done.
	u16 next = g_JIFFY;
	for (u8 step = 0; step < FLIP_STEPS + FLIP_DELAY * (COLUMNS - 1); ++step)
	{
		next += 2;
		while ((i16)(next - g_JIFFY) > 0)
			Halt();
		for (u8 i = 0; i < COLUMNS; ++i)
		{
			u8 own = step - i * FLIP_DELAY; // wraps to a large number before its turn
			if (own < FLIP_STEPS)
				DrawTile(row, i, s_Words[row][i], own < 3 ? TILE_TYPED : s_Marks[row][i], s_Heights[own]);
		}
	}
}

// Changes the sky on one line of the screen. See export.py for the codes.
static void RecolourLine(const u8* colours, u8 line)
{
	u16 offset = Offset(0, line);
	for (u8 column = 0; column < 32; ++column)
	{
		u8 colour = colours[offset];
		if (colour)
		{
			if ((colour & 0x0F) == 0)
				colour |= VDP_Peek_16K(COLOUR_TABLE + offset) & 0x0F;
			VDP_Poke_16K(colour, COLOUR_TABLE + offset);
		}
		offset += 8;
	}
}

static const u8 s_Stars[][2] = { { 6, 22 }, { 38, 40 }, { 206, 26 }, { 232, 44 }, { 20, 62 }, { 200, 60 } };

static void NightFall(void)
{
	for (u8 line = 0; line < 192; ++line)
	{
		if ((line & 1) == 0)
			Halt();
		RecolourLine(g_Night, line);
		for (u8 i = 0; i < numberof(s_Stars); ++i)
			if (s_Stars[i][1] + 16 == line)
				VDP_SetSpriteSM1(2 + i, s_Stars[i][0], s_Stars[i][1], 4, (i & 1) ? WHITE : GREY);
		if (line == 104)
			VDP_SetSpriteSM1(1, 208, 86, 0, GREY); // craters on the moon
	}
}

static void DayBreak(void)
{
	for (u8 line = 192; line-- > 0; )
	{
		if ((line & 1) == 0)
			Halt();
		if (line == 104)
			VDP_HideSprite(1);
		for (u8 i = 0; i < numberof(s_Stars); ++i)
			if (s_Stars[i][1] + 16 == line)
				VDP_HideSprite(2 + i);
		RecolourLine(g_Day, line);
	}
}

static void Twinkle(u8 times)
{
	while (times--)
	{
		for (u8 i = 0; i < numberof(s_Stars); ++i)
		{
			VDP_SetSpriteColorSM1(2 + i, CYAN);
			Wait(6);
			VDP_SetSpriteColorSM1(2 + i, (i & 1) ? WHITE : GREY);
		}
	}
}

void main(void)
{
	VDP_SetMode(VDP_MODE_SCREEN2);
	VDP_EnableDisplay(FALSE);
	VDP_SetColor(BLACK);
	VDP_SetSpriteTables(SPRITE_SHAPES, SPRITE_TABLE);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);
	VDP_LoadSpritePattern(g_Sprites, 0, 12);
	for (u8 i = 0; i < 32; ++i)
		VDP_HideSprite(i);

	// Every character of the screen is different, so it works like a bitmap.
	for (u16 i = 0; i < 768; ++i)
		VDP_Poke_16K((u8)i, NAME_TABLE + i);
	VDP_WriteVRAM_16K(g_Pattern, PATTERN_TABLE, SCREEN_SIZE);

	for (;;)
	{
		VDP_WriteVRAM_16K(g_Colour, COLOUR_TABLE, SCREEN_SIZE);
		VDP_WriteVRAM_16K(g_Pattern, PATTERN_TABLE, SCREEN_SIZE);
		VDP_EnableDisplay(TRUE);
		Wait(60);
		u16 start = g_JIFFY;
		for (u8 i = 0; i < 60; ++i)
			DrawTile(5, i % COLUMNS, G_A, TILE_TYPED, HEIGHT_8);
		g_Timing[0] = g_JIFFY - start;
		VDP_WriteVRAM_16K(g_Pattern, PATTERN_TABLE, SCREEN_SIZE); // clear them again
		for (u8 row = 0; row < 4; ++row)
		{
			TypeWord(row);
			start = g_JIFFY;
			FlipRow(row);
			g_Timing[1] = g_JIFFY - start;
			Wait(30);
		}
		start = g_JIFFY;
		NightFall();
		g_Timing[2] = g_JIFFY - start;
		Twinkle(4);
		DayBreak();
		Wait(90);
	}
}
