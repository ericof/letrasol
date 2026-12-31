#include "stop.h"
#include "bios.h"
#include "disk.h"
#include "dos.h"
#include "sound.h"

#define DOS_DIRECT_INPUT 0x07 // waits for a key, without showing it

static void Bios(u16 routine)
{
	DOS_InterSlotCall(g_EXPTBL[0], routine);
}

static void WaitAndExit(void)
{
	DOS_StringOutput("\r\n\r\nPress any key.\r\n$");
	Bios(R_KILBUF);
	DOS_Call(DOS_DIRECT_INPUT);
	DOS_Exit0();
}

void Stop_Quit(void)
{
	Sound_Finalize();
	Disk_Finalize();
	Bios(R_KILBUF);
	Bios(R_INITXT);
	DOS_Exit0();
}

void Stop_File(const c8* name, u8 problem)
{
	Sound_Finalize();
	Disk_Finalize();
	Bios(R_INITXT);
	DOS_StringOutput(problem == DISK_MISSING ? "This disk has no file $" : "Cannot read the file $");
	for (u8 i = 0; i < 11; ++i)
	{
		if (i == 8)
			DOS_CharOutput('.');
		if (name[i] != ' ')
			DOS_CharOutput(name[i]);
	}
	WaitAndExit();
}

void Stop_Memory(void)
{
	DOS_StringOutput("LETRASOL needs more free memory.\r\n\r\n"
		"Hold CTRL while the computer starts:\r\n"
		"it leaves out the second disk drive.$");
	WaitAndExit();
}
