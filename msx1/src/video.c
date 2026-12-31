#include "video.h"
#include "vdp.h"

#define BLACK 1

void Video_Initialize(void)
{
	VDP_SetMode(VDP_MODE_SCREEN2);
	Video_Show(FALSE);
	VDP_SetColor(BLACK);
	VDP_SetSpriteTables(VIDEO_SHAPES, VIDEO_SPRITES);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);
	VDP_DisableSpritesFrom(0);
	for (u16 i = 0; i < 768; ++i)
		VDP_Poke_16K((u8)i, VIDEO_NAMES + i);
}

void Video_Show(bool on)
{
	VDP_EnableDisplay(on);
}
