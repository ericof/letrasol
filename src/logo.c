#include "logo.h"
#include "video.h"
#include "../gen/atlas.h"

#define TICK_FRAMES 3 // a tick is 50 ms at 60 Hz, 60 ms at 50 Hz
#define LOOP_TICKS  141 // about 7 seconds
#define LETTERS     5 // L, E, T, R, A: SOL changes with the palette only
#define FLIP_TICKS  6
#define IDLE        0xFF
#define SUN         11 // the palette entry of SOL and of the sun

// The rows of the logo picture
enum { FILL_GREEN, FILL_YELLOW, FILL_GREY };

enum { DO_FLIP, DO_GLOW, DO_DUSK, DO_DAWN };
#define FLIP(letter, fill) ((letter) << 4 | (fill))

typedef struct
{
	u8 tick;
	u8 action;
	u8 arg; // FLIP(letter, fill), a glow level, or a step of the fade
} Event;

// In order of tick. Several events can share one.
static const Event s_Events[] =
{
	// Two letters were in the wrong place: they turn green.
	{ 17, DO_FLIP, FLIP(1, FILL_GREEN) },
	{ 23, DO_FLIP, FLIP(3, FILL_GREEN) },
	// The word is found: SOL glows, twice.
	{ 33, DO_GLOW, 1 }, { 36, DO_GLOW, 2 }, { 39, DO_GLOW, 3 }, { 44, DO_GLOW, 2 }, { 47, DO_GLOW, 0 },
	{ 52, DO_GLOW, 1 }, { 55, DO_GLOW, 2 }, { 58, DO_GLOW, 3 }, { 63, DO_GLOW, 2 }, { 66, DO_GLOW, 0 },
	// Night falls, and the letters turn grey one after another.
	{ 71, DO_FLIP, FLIP(0, FILL_GREY) },
	{ 73, DO_DUSK, 1 },
	{ 74, DO_FLIP, FLIP(1, FILL_GREY) },
	{ 75, DO_DUSK, 2 },
	{ 77, DO_FLIP, FLIP(2, FILL_GREY) }, { 77, DO_DUSK, 3 },
	{ 79, DO_DUSK, 4 },
	{ 80, DO_FLIP, FLIP(3, FILL_GREY) },
	{ 81, DO_DUSK, 5 },
	{ 83, DO_FLIP, FLIP(4, FILL_GREY) }, { 83, DO_DUSK, 6 },
	{ 85, DO_DUSK, 7 },
	// Day comes back, with the letters as they were at the start.
	{ 116, DO_FLIP, FLIP(0, FILL_GREEN) },
	{ 118, DO_DAWN, 1 },
	{ 119, DO_FLIP, FLIP(1, FILL_YELLOW) },
	{ 120, DO_DAWN, 2 },
	{ 122, DO_FLIP, FLIP(2, FILL_GREEN) }, { 122, DO_DAWN, 3 },
	{ 124, DO_DAWN, 4 },
	{ 125, DO_FLIP, FLIP(3, FILL_YELLOW) },
	{ 126, DO_DAWN, 5 },
	{ 128, DO_FLIP, FLIP(4, FILL_GREEN) }, { 128, DO_DAWN, 6 },
	{ 130, DO_DAWN, 7 },
};
#define EVENT_COUNT (sizeof(s_Events) / sizeof(s_Events[0]))

// The sun's colour as it glows: day, then brighter. 0GGG0RRR0BBB, as the VDP takes it.
static const u16 s_Glow[] = { 0x0674, 0x0675, 0x0775, 0x0776 };

// The tile heights in the logo picture, and where each one starts.
enum { SIZE_WHOLE, SIZE_28, SIZE_16, SIZE_4 };
static const u8 s_Height[] = { LOGO_H, 28, 16, 4 };
static const u8 s_SizeY[] = { LOGO_Y40, LOGO_Y28, LOGO_Y16, LOGO_Y4 };

// A flipping tile at each tick: it closes, changes colour, and opens.
static const u8 s_FlipSize[FLIP_TICKS] = { SIZE_28, SIZE_16, SIZE_4, SIZE_4, SIZE_16, SIZE_28 };

// An MSX does not start with clean RAM: Logo_Start sets every one of these.
static u16 s_Last; // the jiffy of the last tick
static u8 s_Tick;
static u8 s_Next; // the next event
static u8 s_Phase[LETTERS]; // the tick of each flip, or IDLE
static u8 s_From[LETTERS], s_To[LETTERS]; // the colours of each flip

static void DrawTile(u8 letter, u8 fill, u8 size)
{
	u8 slot = g_LogoSlot[fill * LETTERS + letter];
	u8 height = s_Height[size];
	u8 gap = (LOGO_H - height) / 2; // above the tile, and the same below
	u8 x = LOGO_X + letter * LOGO_PITCH;
	if (gap) // what the tile hid shows above and below it
	{
		u8 behind_x = letter * LOGO_W;
		Video_Copy(PAGE_LOGO, behind_x, LOGO_BEHIND_Y, x, LOGO_Y, LOGO_W, gap);
		Video_Copy(PAGE_LOGO, behind_x, LOGO_BEHIND_Y + gap + height, x, LOGO_Y + gap + height, LOGO_W, gap);
	}
	Video_Copy(PAGE_LOGO, (slot % LOGO_PER_ROW) * LOGO_W, s_SizeY[size] + (slot / LOGO_PER_ROW) * height,
		x, LOGO_Y + gap, LOGO_W, height);
}

static void Tick(void)
{
	while (s_Next < EVENT_COUNT && s_Events[s_Next].tick == s_Tick)
	{
		const Event* event = &s_Events[s_Next++];
		u8 letter = event->arg >> 4;
		switch (event->action)
		{
		case DO_FLIP:
			s_From[letter] = s_To[letter];
			s_To[letter] = event->arg & 0x0F;
			s_Phase[letter] = 0;
			break;
		case DO_GLOW: VDP_SetPaletteEntry(SUN, s_Glow[event->arg]); break;
		case DO_DUSK: Video_Blend(g_PaletteDay, g_PaletteNight, event->arg); break;
		case DO_DAWN: Video_Blend(g_PaletteNight, g_PaletteDay, event->arg); break;
		}
	}

	for (u8 i = 0; i < LETTERS; ++i)
	{
		u8 phase = s_Phase[i];
		if (phase == IDLE)
			continue;
		if (phase == FLIP_TICKS)
		{
			DrawTile(i, s_To[i], SIZE_WHOLE);
			s_Phase[i] = IDLE;
			continue;
		}
		DrawTile(i, (phase < FLIP_TICKS / 2) ? s_From[i] : s_To[i], s_FlipSize[phase]);
		s_Phase[i] = phase + 1;
	}

	if (++s_Tick == LOOP_TICKS)
	{
		s_Tick = 0;
		s_Next = 0;
	}
}

void Logo_Start(void)
{
	s_Last = g_JIFFY;
	s_Tick = 0;
	s_Next = 0;
	for (u8 i = 0; i < LETTERS; ++i)
	{
		s_Phase[i] = IDLE;
		s_From[i] = s_To[i] = (i & 1) ? FILL_YELLOW : FILL_GREEN; // as in the ROM picture
	}
}

void Logo_Update(void)
{
	u16 late = g_JIFFY - s_Last;
	if (late < TICK_FRAMES)
		return;
	// Keep to the beat when a tick took long, but do not rush to catch up after a stop.
	s_Last = (late < 2 * TICK_FRAMES) ? s_Last + TICK_FRAMES : g_JIFFY;
	Tick();
}

void Logo_Stop(void)
{
	VDP_SetPalette(g_PaletteDay);
}
