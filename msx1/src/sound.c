#include "sound.h"
#include "memory.h"
#include "places.h"
#include "stick.h"
#include "video.h"
#include "../../src/controls.h"
#include "../../src/music.h"
#include "ayfx/ayfx_player.h"

// There is RAM at 0038h, with a jump to the kernel in boot/loader.asm, which calls
// the BIOS. The jump goes through here first. The hooks of the BIOS are no good for
// this: they run with the BIOS in place of this program. While the disk is read,
// the BIOS gets the interrupt and this does not run.
#define VECTOR 0x0039 // the address in the jump

// The file that Screens_Initialize loads: gen/music.h declares it.
__at(MUSIC_ADDRESS) const u8 g_Music[MUSIC_ROOM];

static u16 s_KernelInterrupt;
static volatile bool s_Muted;

static void Update(void)
{
	Video_Interrupt(); // first, while the screen is not being drawn
	Controls_Poll();
	Stick_Poll();
	if (s_Muted)
		return;
	Music_Update();
	// ayFX leaves a frame of volume 0 to what is already there, which would hold the
	// last note: start each frame silent.
	g_PSG_Regs[0][PSG_REG_AMP_C] = 0;
	ayFX_Update();
	PSG_Apply();
}

static void Interrupt(void) __naked
{
	__asm
		push	af
		push	bc
		push	de
		push	hl
		push	ix
		push	iy
		call	_Update
		pop		iy
		pop		ix
		pop		hl
		pop		de
		pop		bc
		pop		af
		push	hl
		ld		hl, (_s_KernelInterrupt)
		ex		(sp), hl
		ret // to the kernel, with every register as it was
	__endasm;
}

void Sound_Initialize(void)
{
	// RAM is not cleared at power-on, and PSG_Apply sends all of this every frame.
	for (u8 i = 0; i < 16; ++i)
		g_PSG_Regs[0][i] = 0;
	g_PSG_Regs[0][PSG_REG_MIXER] = 0x3F; // tone and noise off on every channel

	// ayFX_InitBank only reads the bank, but takes a plain void*.
#pragma save
#pragma disable_warning 357
	ayFX_InitBank((void*)g_Sfx);
#pragma restore
	ayFX_SetMode(AYFX_MODE_FIXED);
	ayFX_SetChannel(PSG_CHANNEL_C);
	ayFX_Stop();
	Music_Initialize();
	s_Muted = TRUE;

	DisableInterrupt();
	s_KernelInterrupt = Peek16(VECTOR);
	Poke16(VECTOR, (u16)Interrupt);
	EnableInterrupt();
}

void Sound_Play(u8 effect)
{
	DisableInterrupt(); // the interrupt reads what this changes
	ayFX_PlayBank(effect, g_SfxPriority[effect]);
	EnableInterrupt();
}

__sfr __at(0xA0) s_Register;
__sfr __at(0xA1) s_Write;

void Sound_Mute(void)
{
	s_Muted = TRUE;
	for (u8 i = PSG_REG_AMP_A; i <= PSG_REG_AMP_C; ++i)
	{
		DisableInterrupt(); // the joysticks use the same chip
		s_Register = i;
		s_Write = 0;
		EnableInterrupt();
	}
}

void Sound_Unmute(void)
{
	s_Muted = FALSE;
}
