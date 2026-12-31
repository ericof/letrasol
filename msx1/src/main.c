// LETRASOL for MSX1: 64 KB of RAM and a disk drive.
#include "stick.h"
#include "screens.h"
#include "sound.h"
#include "video.h"
#include "../../src/controls.h"

void main(void)
{
	Controls_Initialize();
	Stick_Initialize();
	Video_Initialize();
	Screens_Initialize(); // loads the music
	Sound_Initialize();
	for (;;)
	{
		u8 language = Screens_Title();
		Screens_Game(language);
	}
}
