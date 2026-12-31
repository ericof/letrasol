#include "sound.h"
#include "disk.h"
#include "memory.h"
#include "../../src/controls.h"
#include "../../src/music.h"

// Under MSX-DOS there is RAM at 0038h, with a jump to the handler that calls the
// BIOS. The jump goes through here first. The hooks of the BIOS are no good for
// this: they run with the BIOS in place of this program.
#define VECTOR 0x0039 // the address in the jump

static u16 s_DosInterrupt;

static void Update(void)
{
	if (!g_DiskBusy)
		Controls_Poll();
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
		ld		hl, (_s_DosInterrupt)
		ex		(sp), hl
		ret // to the handler of MSX-DOS, with every register as it was
	__endasm;
}

void Sound_Initialize(void)
{
	DisableInterrupt();
	s_DosInterrupt = Peek16(VECTOR);
	Poke16(VECTOR, (u16)Interrupt);
	EnableInterrupt();
}

void Sound_Finalize(void)
{
	DisableInterrupt();
	Poke16(VECTOR, s_DosInterrupt);
	EnableInterrupt();
}

// src/controls.c calls this for F1. There is no music yet.
void Music_Toggle(void)
{
}
