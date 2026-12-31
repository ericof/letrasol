#include "logo.h"
#include "places.h"
#include "video.h"
#include "system.h"

#define TICK_FRAMES 3
#define LOOP_TICKS  141 // about 7 seconds
#define LETTERS     5
#define COLUMNS     5 // of a tile
#define TILE_SIZE   (COLUMNS * LOGO_LINES)
#define FLIP_TICKS  6
#define IDLE        0xFF

enum { FILL_GREEN, FILL_YELLOW, FILL_GREY };
static const u8 s_Fill[][3] = // the first two lines, the middle, and the last three
{
	{ COLOUR_LGREEN, COLOUR_GREEN, COLOUR_DGREEN },
	{ COLOUR_LYELLOW, COLOUR_DYELLOW, COLOUR_DYELLOW },
	{ COLOUR_WHITE, COLOUR_GREY, COLOUR_GREY },
};

// SOL: how many lines are white, from the top. As the picture has it, then
// brighter, and last the moon.
static const u8 s_Shine[] = { 2, 14, 27, 40 };
#define MOON     4
#define INK_TURN 22 // the line where the letters of SOL get darker

enum { DO_FLIP, DO_SUN };
#define FLIP(letter, fill) ((letter) << 4 | (fill))
typedef struct { u8 tick, action, arg; } Event;

// In order of tick. Several events can share one.
static const Event s_Events[] =
{
	{ 17, DO_FLIP, FLIP(1, FILL_GREEN) },
	{ 23, DO_FLIP, FLIP(3, FILL_GREEN) },
	{ 33, DO_SUN, 1 }, { 36, DO_SUN, 2 }, { 39, DO_SUN, 3 }, { 44, DO_SUN, 2 }, { 47, DO_SUN, 0 },
	{ 52, DO_SUN, 1 }, { 55, DO_SUN, 2 }, { 58, DO_SUN, 3 }, { 63, DO_SUN, 2 }, { 66, DO_SUN, 0 },
	{ 71, DO_FLIP, FLIP(0, FILL_GREY) },
	{ 74, DO_FLIP, FLIP(1, FILL_GREY) },
	{ 77, DO_FLIP, FLIP(2, FILL_GREY) }, { 78, DO_SUN, MOON },
	{ 80, DO_FLIP, FLIP(3, FILL_GREY) },
	{ 83, DO_FLIP, FLIP(4, FILL_GREY) },
	{ 116, DO_FLIP, FLIP(0, FILL_GREEN) },
	{ 119, DO_FLIP, FLIP(1, FILL_YELLOW) },
	{ 122, DO_FLIP, FLIP(2, FILL_GREEN) }, { 123, DO_SUN, 0 },
	{ 125, DO_FLIP, FLIP(3, FILL_YELLOW) },
	{ 128, DO_FLIP, FLIP(4, FILL_GREEN) },
};

// The heights of a flip, as rows of g_LogoLine.
static const u8 s_Heights[FLIP_TICKS] = { 1, 2, 3, 3, 2, 1 };

// Logo_Initialize sets every one of these.
static u16 s_Last; // the jiffy of the last tick
static u8 s_Tick, s_Next;
static u8 s_Phase[LETTERS]; // the tick of each flip, or IDLE
static u8 s_From[LETTERS], s_To[LETTERS];

static u8 Shade(const u8* fill, u8 line)
{
	return fill[(line < 2) ? 0 : (line < LOGO_LINES - 3) ? 1 : 2];
}

// Around a tile that is not at its full height there is black, like on the board.
// The bytes are ready before the interrupt, at PLACE_NIGHT, which the title does not
// use, and go out right after it.
static void DrawTile(u8 letter, u8 fill, u8 height)
{
	const u8* lines = g_LogoLine + height * (u16)LOGO_LINES;
	const u8* from = PLACE_KEYS + letter * (u16)TILE_SIZE;
	u8* patterns = PLACE_NIGHT;
	u8* colours = patterns + TILE_SIZE;
	u8 column = LETRA_COLUMN + letter * COLUMNS;
	for (u8 i = 0; i < LOGO_LINES; ++i)
	{
		u8 line = lines[i];
		colours[i] = ON_BLACK((line == NO_LINE) ? COLOUR_BLACK : Shade(s_Fill[fill], line));
	}
	u8* to = patterns;
	for (u8 c = 0; c < COLUMNS; ++c, from += LOGO_LINES)
		for (u8 i = 0; i < LOGO_LINES; ++i)
		{
			u8 line = lines[i];
			*to++ = (line == NO_LINE) ? 0 : from[line];
		}
	Halt();
	for (u8 c = 0; c < COLUMNS; ++c, ++column, patterns += LOGO_LINES)
	{
		Video_WriteColumn(patterns, VIDEO_PATTERNS, column, LETRA_Y, LOGO_LINES);
		Video_WriteColumn(colours, VIDEO_COLOURS, column, LETRA_Y, LOGO_LINES);
	}
}

// The patterns of SOL never change: a 1 is the tile, and a 0 the letter.
static void ColourSun(u8 shine)
{
	u8 tile[LOGO_LINES], edge[LOGO_LINES];
	for (u8 i = 0; i < LOGO_LINES; ++i)
	{
		u8 fill, ink;
		if (shine == MOON)
		{
			fill = (i < INK_TURN) ? COLOUR_WHITE : COLOUR_GREY;
			ink = (i < INK_TURN) ? COLOUR_LBLUE : COLOUR_BLUE;
		}
		else
		{
			fill = (i < s_Shine[shine]) ? COLOUR_WHITE : (i < LOGO_LINES - 3) ? COLOUR_LYELLOW : COLOUR_DYELLOW;
			ink = (i < INK_TURN) ? COLOUR_RED : COLOUR_DRED;
		}
		tile[i] = fill << 4 | ink;
		edge[i] = ON_BLACK(fill);
	}
	for (u8 i = 0; i < 3 * COLUMNS; ++i)
		Video_WriteColumn((i % COLUMNS == COLUMNS - 1) ? edge : tile, VIDEO_COLOURS, SOL_COLUMN + i, SOL_Y, LOGO_LINES);
}

void Logo_Initialize(const u8* patterns)
{
	u8* to = PLACE_KEYS;
	for (u8 c = 0; c < LETTERS * COLUMNS; ++c)
		for (u8 i = 0; i < LOGO_LINES; ++i)
			*to++ = patterns[STRIP(LETRA_COLUMN + c, LETRA_Y + i)];
	s_Last = g_JIFFY;
	s_Tick = s_Next = 0;
	for (u8 i = 0; i < LETTERS; ++i)
	{
		s_Phase[i] = IDLE;
		s_From[i] = s_To[i] = (i & 1) ? FILL_YELLOW : FILL_GREEN; // as in the picture
	}
}

static void Tick(void)
{
	while (s_Next < numberof(s_Events) && s_Events[s_Next].tick == s_Tick)
	{
		const Event* event = &s_Events[s_Next++];
		if (event->action == DO_SUN)
		{
			ColourSun(event->arg);
			continue;
		}
		u8 letter = event->arg >> 4;
		s_From[letter] = s_To[letter];
		s_To[letter] = event->arg & 0x0F;
		s_Phase[letter] = 0;
	}
	for (u8 i = 0; i < LETTERS; ++i)
	{
		u8 phase = s_Phase[i];
		if (phase == IDLE)
			continue;
		if (phase == FLIP_TICKS)
		{
			DrawTile(i, s_To[i], 0);
			s_Phase[i] = IDLE;
			continue;
		}
		DrawTile(i, (phase < FLIP_TICKS / 2) ? s_From[i] : s_To[i], s_Heights[phase]);
		s_Phase[i] = phase + 1;
	}
	if (++s_Tick == LOOP_TICKS)
		s_Tick = s_Next = 0;
}

void Logo_Update(void)
{
	u16 late = g_JIFFY - s_Last;
	if (late < TICK_FRAMES)
		return;
	// Keep to the beat when a tick took long, but do not rush after a stop.
	s_Last = (late < 2 * TICK_FRAMES) ? s_Last + TICK_FRAMES : g_JIFFY;
	Tick();
}
