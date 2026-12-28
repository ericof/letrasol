#include "video.h"
#include "bank.h"
#include "../gen/atlas.h"

#define PAGE_Y(page) ((u16)(page) << 8)

void Video_Initialize(void)
{
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_EnableDisplay(FALSE);
	VDP_DisableSprite();
	VDP_SetColor(COLOUR_CLEAR);
	VDP_SetPalette(g_PaletteDay);
	VDP_CommandHMMV(0, 0, 256, 1024, 0);
	VDP_CommandWait();
}

void Video_Wait(u8 frames)
{
	u16 start = g_JIFFY;
	while (g_JIFFY - start < frames)
		Halt(); // the interrupt keeps watching the keys
}

void Video_LoadLines(u8 segment, u8 page, u8 y, u8 lines)
{
	// A line is 128 bytes and a page 32 KB, so addresses need 17 bits.
	u16 low = ((u16)y << 7) | ((page & 1) ? 0x8000 : 0);
	VDP_CommandWait();
	VDP_WriteVRAM_128K(Bank_Map(segment), low, page >> 1, (u16)lines << 7);
}

// Each palette byte holds one or two 3-bit levels: 0RRR0BBB, then 00000GGG.
static u8 Blend(u8 from, u8 to, u8 step)
{
	return (u8)((from * (7 - step) + to * step + 3) / 7);
}

void Video_Blend(const u8* from, const u8* to, u8 step)
{
	u8 palette[32];
	for (u8 i = 0; i < 32; ++i)
		palette[i] = (Blend(from[i] >> 4, to[i] >> 4, step) << 4) | Blend(from[i] & 7, to[i] & 7, step);
	VDP_SetPalette(palette);
}

void Video_Fade(const u8* from, const u8* to)
{
	for (u8 step = 1; step <= 7; ++step)
	{
		Video_Wait(5);
		Video_Blend(from, to, step);
	}
}

void Video_Restore(u8 x, u8 y, u16 w, u8 h)
{
	VDP_CommandHMMM(x, PAGE_Y(PAGE_BACKGROUND) + y, x, y, w, h);
}

void Video_Copy(u8 page, u8 from_x, u8 from_y, u8 x, u8 y, u8 w, u8 h)
{
	VDP_CommandHMMM(from_x, PAGE_Y(page) + from_y, x, y, w, h);
}

void Video_Fill(u8 x, u8 y, u8 w, u8 h, u8 colour)
{
	VDP_CommandLMMV(x, y, w, h, colour, VDP_OP_IMP);
}

void Video_Box(u8 x, u8 y, u8 w, u8 h, u8 fill, u8 edge)
{
	Video_Fill(x, y, w, h, edge);
	Video_Fill(x + 1, y + 1, w - 2, h - 2, fill);
}

void Video_Stamp(u8 from_x, u8 from_y, u8 x, u8 y, u8 w, u8 h)
{
	VDP_CommandLMMM(from_x, PAGE_Y(PAGE_ATLAS) + from_y, x, y, w, h, VDP_OP_TIMP);
}

u8 Video_Text(u8 x, u8 y, const u8* glyphs, u8 ink)
{
	u8 ink_y = ATLAS_SMALL_Y + ink * ATLAS_SMALL_INK_H;
	for (; *glyphs != GLYPH_END; ++glyphs)
	{
		if (*glyphs != GLYPH_SPACE)
		{
			u8 row = *glyphs / ATLAS_SMALL_PER_ROW;
			u8 column = *glyphs % ATLAS_SMALL_PER_ROW;
			// Cells start 3 lines above the letter, where accents go.
			Video_Stamp(column * ATLAS_SMALL_W, ink_y + row * ATLAS_SMALL_H, x, y - 3, ATLAS_SMALL_W, ATLAS_SMALL_H);
		}
		x += ATLAS_SMALL_W;
	}
	return x;
}

u8 Video_BigText(u8 x, u8 y, const u8* glyphs)
{
	for (; *glyphs != GLYPH_END; ++glyphs)
	{
		if (*glyphs != GLYPH_SPACE)
		{
			u8 row = *glyphs / ATLAS_BIG_PER_ROW;
			u8 column = *glyphs % ATLAS_BIG_PER_ROW;
			Video_Stamp(column * ATLAS_BIG_W, ATLAS_BIG_Y + row * ATLAS_BIG_H, x, y, ATLAS_BIG_W, ATLAS_BIG_H);
		}
		x += ATLAS_BIG_W;
	}
	return x;
}

u8 Video_TextLength(const u8* glyphs)
{
	u8 length = 0;
	while (glyphs[length] != GLYPH_END)
		++length;
	return length;
}
