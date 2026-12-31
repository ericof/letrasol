// LETRASOL for MSX1: 64 KB of RAM, a disk drive and MSX-DOS 1.
#include "disk.h"
#include "places.h"
#include "screens.h"
#include "sound.h"
#include "stop.h"
#include "video.h"
#include "dos.h"
#include "../../src/controls.h"

void main(void)
{
	u16 top = DOS_TPAUpperAddr;
	if (top < MEMORY_NEEDED)
		Stop_Memory();
	Disk_Initialize(top);
	Controls_Initialize();
	Sound_Initialize();
	Screens_Initialize();
	Video_Initialize();
	while (Screens_Title())
		Screens_Game();
	Stop_Quit();
}
