// LETRASOL for MSX1: 64 KB of RAM and a disk drive.
#include "screens.h"
#include "sound.h"
#include "video.h"
#include "../../src/controls.h"

void main(void)
{
	Controls_Initialize();
	Sound_Initialize();
	Screens_Initialize();
	Video_Initialize();
	for (;;)
	{
		Screens_Title();
		Screens_Game();
	}
}
