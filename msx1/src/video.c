#include "video.h"
#include "memory.h"
#include "system.h"

#define CANVAS_COLUMNS 26 // the widest text
#define BIG_ROWS       14
#define BIG_TOP        3 // blank lines above a letter in g_Letters

// Text is put together here, a column after another, before it goes to the screen.
static u8 s_Canvas[CANVAS_COLUMNS * BIG_ROWS];

#define QUEUE_SIZE 3
static const u8* s_QueueTile[QUEUE_SIZE];
static u16 s_QueueAt[QUEUE_SIZE];
static u8 s_Runs[5]; // the lines of a tile in each character it crosses, then 0
static u8 s_QueueCount;
static volatile bool s_QueueReady;

// What SendColumn takes, besides its arguments.
static u8 s_Lines;
static bool s_Filling; // with one byte, instead of a byte for each line

__sfr __at(0x98) s_Data;
__sfr __at(0x99) s_Control;

// Two bytes that nothing may come between. The video chip takes a register's value
// and number, or an address.
static void Send(u8 low, u8 high)
{
	DisableInterrupt();
	s_Control = low;
	s_Control = high;
	EnableInterrupt();
}

#define TO_WRITE    0x40
#define TO_REGISTER 0x80

void Video_Poke(u8 value, u16 at)
{
	Send((u8)at, (u8)(at >> 8) | TO_WRITE);
	s_Data = value;
}

u8 Video_Peek(u16 at)
{
	Send((u8)at, (u8)(at >> 8));
	__asm__("nop\n nop\n nop\n nop"); // the chip needs 29 cycles to get the byte
	return s_Data;
}

void Video_Write(const u8* from, u16 at, u16 count) __NAKED
{
	from; // HL
	at; // DE
	count; // on the stack, for this function to remove
	__asm
		di
		ld		a, e
		out		(0x99), a
		ld		a, d
		or		#0x40
		ei
		out		(0x99), a
		pop		de				// the return address
		pop		bc
		push	de
		ld		a, c			// B counts the bytes, and A the groups of 256
		ld		e, b
		ld		b, a
		or		a
		jr		z, write_start
		inc		e
	write_start:
		ld		c, #0x98
	write_byte:
		outi
		jp		nz, write_byte	// 29 cycles
		dec		e
		jp		nz, write_byte
		ret
	__endasm;
}

// SCREEN 2, sprites of 16x16, a black border. The tables are where video.h says.
#define SCREEN_OFF 0xA2
#define SCREEN_ON  0xE2
static const u8 s_Registers[] =
{
	0x02, SCREEN_OFF, VIDEO_NAMES >> 10, 0xFF, 0x03, VIDEO_SPRITES >> 7, VIDEO_SHAPES >> 11, COLOUR_BLACK,
};

void Video_Initialize(void)
{
	for (u8 i = 0; i < sizeof(s_Registers); ++i)
		Send(s_Registers[i], i | TO_REGISTER);
	Video_Write(g_Sprites, VIDEO_SHAPES, SHAPE_COUNT * 32);
	Video_HideSprites();
	s_QueueCount = 0;
	s_QueueReady = FALSE;
	s_Filling = FALSE;
	for (u16 i = 0; i < 768; ++i)
		Video_Poke((u8)i, VIDEO_NAMES + i);
}

void Video_Show(bool on)
{
	Send(on ? SCREEN_ON : SCREEN_OFF, 1 | TO_REGISTER);
}

void Video_Wait(u8 frames)
{
	u16 start = g_JIFFY;
	while (g_JIFFY - start < frames)
		Halt();
}

// Sends s_Lines bytes down a column. Lines follow each other in video memory only
// inside a character, so they go out in runs of up to 8. 

static void SendColumn(const u8* data, u16 to) __NAKED
{
	data; // HL
	to; // DE
	__asm
		set		6, d			// to write
		ld		a, (_s_Lines)
		ld		c, a
	send_run:
		ld		a, e			// up to the end of the character
		and		#7
		ld		b, a
		ld		a, #8
		sub		b
		cp		c
		jr		c, send_fits
		ld		a, c
	send_fits:
		ld		b, a
		ld		a, c
		sub		b
		push	af				// what is left after this run
		di
		ld		a, e
		out		(0x99), a
		ld		a, d
		out		(0x99), a
		ei
		ld		c, #0x98
		ld		a, (_s_Filling)
		or		a
		jr		nz, send_fill
	send_byte:
		outi
		jp		nz, send_byte	// 29 cycles for each: the least while the screen is on
	send_next:
		ld		a, e
		and		#0xF8
		ld		e, a
		inc		d
		pop		af
		ld		c, a
		jr		nz, send_run
		ret
	send_fill:
		ld		a, (hl)			// the same byte every time
	send_same:
		out		(0x98), a
		nop
		nop
		djnz	send_same		// 36 cycles
		jr		send_next
	__endasm;
}

void Video_Fill(u16 table, u8 column, u8 y, u8 columns, u8 lines, u8 value)
{
	u16 at = table + STRIP(column, y);
	s_Lines = lines;
	s_Filling = TRUE;
	for (; columns; --columns, at += 8)
		SendColumn(&value, at);
	s_Filling = FALSE;
}

void Video_WriteColumn(const u8* data, u16 table, u8 column, u8 y, u8 lines)
{
	s_Lines = lines;
	SendColumn(data, table + STRIP(column, y));
}

void Video_SendTile(const u8* tile, u8 column, u8 y)
{
	Video_WriteColumn(tile, VIDEO_PATTERNS, column, y, TILE_LINES);
	Video_WriteColumn(tile + TILE_LINES, VIDEO_PATTERNS, column + 1, y, TILE_LINES);
	for (u8 i = 0; i < 3; ++i)
		Video_WriteColumn(tile + (2 + i) * TILE_LINES, VIDEO_COLOURS, column + i, y, TILE_LINES);
}

void Video_QueueTile(const u8* tile, u8 column, u8 y)
{
	s_QueueTile[s_QueueCount] = tile;
	s_QueueAt[s_QueueCount] = STRIP(column, y);
	++s_QueueCount;
	// All the tiles of a queue are in the same row.
	u8 left = TILE_LINES, run = 8 - (y & 7);
	for (u8* to = s_Runs; ; run = 8)
	{
		if (run > left)
			run = left;
		*to++ = run;
		if (run == 0)
			break;
		left -= run;
	}
}

// Sends a column of a tile, from the interrupt only: nothing else may use the video
// chip meanwhile. The runs are counted before, because the first row of the board
// is on the screen 5.6 ms after the interrupt, and 3 tiles have to be out by then.
// Returns where the next column begins.
static const u8* SendQueued(const u8* data, u16 to) __NAKED
{
	data; // HL
	to; // DE
	__asm
		set		6, d			// to write
		ld		c, #0x98
		ld		iy, #_s_Runs
		ld		b, 0 (iy)
	queued_run:
		ld		a, e
		out		(0x99), a
		ld		a, d
		out		(0x99), a
	queued_byte:
		outi
		jp		nz, queued_byte	// 29 cycles
		ld		a, e
		and		#0xF8
		ld		e, a
		inc		d
		inc		iy
		ld		b, 0 (iy)
		inc		b
		djnz	queued_run
		ex		de, hl			// the answer goes in DE
		ret
	__endasm;
}

void Video_SendQueue(void)
{
	s_QueueReady = TRUE;
	while (s_QueueReady)
		Halt();
}

void Video_Interrupt(void)
{
	if (!s_QueueReady)
		return;
	for (u8 i = 0; i < s_QueueCount; ++i)
	{
		u16 at = s_QueueAt[i];
		const u8* from = SendQueued(s_QueueTile[i], VIDEO_PATTERNS + at);
		from = SendQueued(from, VIDEO_PATTERNS + 8 + at);
		from = SendQueued(from, VIDEO_COLOURS + at);
		from = SendQueued(from, VIDEO_COLOURS + 8 + at);
		SendQueued(from, VIDEO_COLOURS + 16 + at);
	}
	s_QueueCount = 0;
	s_QueueReady = FALSE;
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

#define HIDDEN 209 // under the screen. 208 would hide all the sprites after it too

void Video_ShowSprite(u8 index, u8 x, u8 y, u8 shape, u8 colour)
{
	u16 at = VIDEO_SPRITES + index * 4;
	Video_Poke(y, at++);
	Video_Poke(x, at++);
	Video_Poke(shape * 4, at++);
	Video_Poke(colour, at);
}

void Video_ColourSprite(u8 index, u8 colour)
{
	Video_Poke(colour, VIDEO_SPRITES + 3 + index * 4);
}

void Video_HideSprite(u8 index)
{
	Video_Poke(HIDDEN, VIDEO_SPRITES + index * 4);
}

void Video_HideSprites(void)
{
	for (u8 i = 0; i < 32; ++i)
		Video_HideSprite(i);
}

void Video_ShowCursor(u8 column, u8 y)
{
	Video_ShowSprite(SPRITE_CURSOR, column << 3, y - 1, SPRITE_CURSOR, COLOUR_CYAN);
}

void Video_HideCursor(void)
{
	Video_HideSprite(SPRITE_CURSOR);
}

void Video_ShowKeyFrame(u8 x, u8 y, u8 width)
{
	// The frame is a line above the key and one below. Sprites show a line late.
	Video_ShowSprite(SPRITE_KEY_LEFT, x, y - 2, SPRITE_KEY_LEFT, COLOUR_RED);
	Video_ShowSprite(SPRITE_KEY_RIGHT, x + width - 16, y - 2, SPRITE_KEY_RIGHT, COLOUR_RED);
}

void Video_HideKeyFrame(void)
{
	Video_HideSprite(SPRITE_KEY_LEFT);
	Video_HideSprite(SPRITE_KEY_RIGHT);
}
