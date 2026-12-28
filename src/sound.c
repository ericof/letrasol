#include "sound.h"
#include "controls.h"
#include "music.h"
#include "ayfx/ayfx_player.h"

#define HOOK_SIZE 5

// What the hook held before. A disk ROM, for one, counts down to stop its
// motor there, so it keeps being called.
static u8 s_OldHook[HOOK_SIZE];

static void Update(void)
{
	Controls_Poll(); // not sound, but it must run every frame too
	Music_Update(); // A and B; the effects come after, over it
	// Channel C is the effects' own. ayFX leaves a frame of volume 0 to what is
	// already there, which would hold the last note: start each frame silent.
	g_PSG_Regs[0][PSG_REG_AMP_C] = 0;
	ayFX_Update();
	PSG_Apply();
}

// The BIOS calls this every frame, with interrupts off and the VDP status in A.
// The old hook gets A as the BIOS left it.
static void Interrupt(void) __naked
{
	__asm
		push	af
		call	_s_OldHook
		call	_Update
		pop		af
		ret
	__endasm;
}

void Sound_Initialize(void)
{
	// RAM is not cleared at power-on, and PSG_Apply sends all of this every frame.
	for (u8 i = 0; i < PSG_REG_MIXER; ++i)
		g_PSG_Regs[0][i] = 0;
	g_PSG_Regs[0][PSG_REG_MIXER] = 0x3F; // tone and noise off on every channel
	for (u8 i = PSG_REG_MIXER + 1; i < 16; ++i)
		g_PSG_Regs[0][i] = 0;

	// ayFX_InitBank only reads the bank, but takes a plain void*.
#pragma save
#pragma disable_warning 357
	ayFX_InitBank((void*)g_Sfx);
#pragma restore
	ayFX_SetMode(AYFX_MODE_FIXED);
	ayFX_SetChannel(PSG_CHANNEL_C);
	ayFX_Stop();
	Music_Initialize();

	DisableInterrupt(); // the hook must not run half written
	for (u8 i = 0; i < HOOK_SIZE; ++i)
		s_OldHook[i] = ((const u8*)H_TIMI)[i];
	BIOS_SetHookDirectCallback(H_TIMI, Interrupt);
	EnableInterrupt();
}

void Sound_Play(u8 effect)
{
	DisableInterrupt(); // the interrupt reads what this changes
	ayFX_PlayBank(effect, g_SfxPriority[effect]);
	EnableInterrupt();
}
