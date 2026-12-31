#include "scene.h"
#include "places.h"
#include "video.h"
#include "system.h"

// Every static variable is set in Scene_Initialize: RAM holds junk at power-on.
static bool s_Dark;
static bool s_Confetti;
static u8 s_LastFrame; // the low byte of JIFFY at the last Scene_Update
static u8 s_Glint, s_GlintWait, s_Star, s_StarWait;

//-----------------------------------------------------------------------------
// Night and day
//-----------------------------------------------------------------------------

// The result panel hides these columns of the scenery.
#define PANEL_TOP    152
// The sky behind the text at the top is as black by day as by night.
#define HEADER_LINES 16
#define PANEL_FIRST  3
#define PANEL_LAST   29
#define HORIZON      118

typedef struct { u8 x, y, shape, colour; } Spot;

// They come out as the night passes them. No more than 4 sprites share a line.
static const Spot s_Spots[] =
{
	{ 6, 22, SHAPE_STARS, COLOUR_GREY }, { 38, 40, SHAPE_STARS, COLOUR_WHITE },
	{ 206, 26, SHAPE_STARS, COLOUR_GREY }, { 232, 44, SHAPE_STARS, COLOUR_WHITE },
	{ 20, 62, SHAPE_STARS, COLOUR_GREY }, { 200, 60, SHAPE_STARS, COLOUR_WHITE },
	{ 208, 87, SHAPE_CRATERS_LEFT, COLOUR_GREY }, { 222, 82, SHAPE_CRATERS_RIGHT, COLOUR_GREY },
};
#define SPOTS numberof(s_Spots)
#define STARS 6

// The colours of one line of the screen. GAME.DAY says what each strip is:
//   0x00  the interface: leave it
//   0xN0  the edge of a tile: change the sky, in the high half, and keep the tile
//   other scenery: replace it
//
// In assembly because two lines have to fit in a frame, with the music. The strips
// are 8 bytes apart, and never cross into another 256 bytes.
static u8 s_Strips; // how many
static u8 s_Table; // the high byte of the night's table, or 0 for the day

static void ColourStrips(const u8* day, u16 at) __NAKED
{
	day; // HL
	at; // DE
	__asm
		ld		a, (_s_Strips)
		ld		b, a
	strip_loop:
		ld		a, (hl)
		or		a
		jr		z, strip_next
		ld		c, a
		ld		a, (_s_Table)
		or		a
		jr		z, strip_coloured
		push	hl
		ld		h, a
		ld		l, c
		ld		c, (hl)
		pop		hl
	strip_coloured:
		ld		a, c
		and		#0x0F
		jr		nz, strip_write
		di						// the edge of a tile: read the tile's colour
		ld		a, e
		out		(0x99), a
		ld		a, d
		ei
		out		(0x99), a
		ex		(sp), hl		// give the video chip its time
		ex		(sp), hl
		in		a, (0x98)
		and		#0x0F
		or		c
		ld		c, a
	strip_write:
		di
		ld		a, e
		out		(0x99), a
		ld		a, d
		or		#0x40
		ei
		out		(0x99), a
		ld		a, c
		out		(0x98), a
	strip_next:
		ld		a, l
		add		a, #8
		ld		l, a
		ld		a, e
		add		a, #8
		ld		e, a
		djnz	strip_loop
		ret
	__endasm;
}

static void ColourLine(u8 line)
{
	if (line < HEADER_LINES)
		return;
	u16 at = STRIP(0, line);
	s_Table = s_Dark ? ((u16)PLACE_NIGHT >> 8) + (line >= HORIZON) : 0;
	s_Strips = 32;
	if (line >= PANEL_TOP)
	{
		s_Strips = 31 - PANEL_LAST;
		ColourStrips(PLACE_DAY + at + (PANEL_LAST + 1) * 8, VIDEO_COLOURS + (PANEL_LAST + 1) * 8 + at);
		s_Strips = PANEL_FIRST;
	}
	ColourStrips(PLACE_DAY + at, VIDEO_COLOURS + at);
}

static void ShowSpot(u8 spot, u8 line)
{
	const Spot* s = &s_Spots[spot];
	if ((u8)(s->y + 16) != line)
		return;
	if (s_Dark)
		Video_ShowSprite(SPRITE_COUNT + spot, s->x, s->y - 1, s->shape, s->colour);
	else
		Video_HideSprite(SPRITE_COUNT + spot);
}

void Scene_Night(void)
{
	s_Dark = TRUE;
	for (u8 line = 0; line < SCREEN_LINES; ++line)
	{
		if ((line & 1) == 0)
			Halt();
		ColourLine(line);
		for (u8 i = 0; i < SPOTS; ++i)
			ShowSpot(i, line);
	}
}

void Scene_Day(void)
{
	if (!s_Dark)
		return;
	s_Dark = FALSE;
	for (u8 line = SCREEN_LINES; line; )
	{
		--line;
		if (line & 1)
			Halt();
		for (u8 i = 0; i < SPOTS; ++i)
			ShowSpot(i, line);
		ColourLine(line);
	}
}

//-----------------------------------------------------------------------------
// The sea and the stars
//-----------------------------------------------------------------------------

#define GLINT_FRAMES 5
#define STAR_FRAMES  9

// A glint is a strip of the sea with a light dash. One at a time shines.
static void ColourGlint(bool shines)
{
	u16 at = g_Glints[s_Glint];
	u8 colours = PLACE_DAY[at];
	if (s_Dark)
		colours = (PLACE_NIGHT + 256)[colours];
	if (shines)
		colours = COLOUR_WHITE << 4 | (colours & 0x0F);
	Video_Poke(colours, VIDEO_COLOURS + at);
}

static void MoveSea(void)
{
	if (--s_GlintWait)
		return;
	s_GlintWait = GLINT_FRAMES;
	ColourGlint(FALSE);
	if (++s_Glint == GLINT_COUNT)
		s_Glint = 0;
	ColourGlint(TRUE);
}

static void Twinkle(void)
{
	if (--s_StarWait)
		return;
	s_StarWait = STAR_FRAMES;
	Video_ColourSprite(SPRITE_COUNT + s_Star, s_Spots[s_Star].colour);
	if (++s_Star == STARS)
		s_Star = 0;
	Video_ColourSprite(SPRITE_COUNT + s_Star, COLOUR_CYAN);
}

//-----------------------------------------------------------------------------
// Confetti
//-----------------------------------------------------------------------------

// The MSX1 shows 4 sprites on a line, and drops the rest. So the paper falls in 4
// lanes, two at each side of the board, 8 sprites in each. In a lane they all
// have the same speed and are 19 lines apart, so they never share a line.
#define LANES       4
#define LANE_SIZE   8
#define PITCH       19
#define FALL        (LANE_SIZE * PITCH) // from above the screen down to the panel
#define SPRITES     (LANES * LANE_SIZE)

static const u8 s_LaneX[LANES] = { 2, 28, 194, 222 };
static const u16 s_LaneSpeed[LANES] = { 0x0120, 0x0190, 0x0160, 0x00F0 }; // in 1/256 of a line
static const u8 s_Shift[] = { 0, 7, 3, 9, 1, 6, 10, 4 }; // to the right, by sprite
static const u8 s_Sway[] = { 0, 1, 2, 3, 3, 2, 1, 0 };
static const u8 s_Paper[] = { COLOUR_LGREEN, COLOUR_LYELLOW, COLOUR_WHITE, COLOUR_CYAN, COLOUR_LRED };

static u16 s_LaneY[LANES]; // in 1/256 of a line
static u8 s_Sprites[SPRITES * 4]; // as video memory has them: y, x, shape, colour

static void MoveConfetti(void)
{
	u8* to = s_Sprites;
	u8 beat = (u8)g_JIFFY >> 3;
	for (u8 lane = 0; lane < LANES; ++lane)
	{
		u16 top = s_LaneY[lane] + s_LaneSpeed[lane];
		if (top >= FALL * 256u)
			top -= FALL * 256u;
		s_LaneY[lane] = top;
		u8 y = top >> 8, x = s_LaneX[lane];
		for (u8 i = 0; i < LANE_SIZE; ++i)
		{
			*to++ = y - 17; // the first lines are above the screen: 239 to 255
			*to++ = x + s_Shift[i] + s_Sway[(beat + i) & 7];
			to += 2;
			y += PITCH;
			if (y >= FALL)
				y -= FALL;
		}
	}
}

void Scene_StartConfetti(void)
{
	u8* to = s_Sprites;
	u8 paper = 0;
	for (u8 lane = 0; lane < LANES; ++lane)
		s_LaneY[lane] = lane * (u16)(5 * 256);
	for (u8 i = 0; i < SPRITES; ++i)
	{
		to += 2;
		*to++ = (SHAPE_CONFETTI + (i & 3)) * 4;
		*to++ = s_Paper[paper];
		if (++paper == numberof(s_Paper))
			paper = 0;
	}
	MoveConfetti();
	s_Confetti = TRUE;
}

void Scene_StopConfetti(void)
{
	if (!s_Confetti)
		return;
	s_Confetti = FALSE;
	Video_HideSprites();
}

//-----------------------------------------------------------------------------

void Scene_Initialize(void)
{
	s_Dark = FALSE;
	s_Confetti = FALSE;
	s_LastFrame = (u8)g_JIFFY;
	s_Glint = s_Star = 0;
	s_GlintWait = GLINT_FRAMES;
	s_StarWait = STAR_FRAMES;
}

void Scene_Update(void)
{
	if (s_Confetti) // send it at once after the interrupt, before the screen is drawn
	{
		Halt();
		Video_Write(s_Sprites, VIDEO_SPRITES, sizeof(s_Sprites));
		MoveConfetti();
	}
	else if (s_LastFrame == (u8)g_JIFFY)
		return;
	s_LastFrame = (u8)g_JIFFY;
	MoveSea();
	if (s_Dark)
		Twinkle();
}
