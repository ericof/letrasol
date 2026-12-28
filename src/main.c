// LETRASOL: a five-letter word game for the MSX2.
#include "controls.h"
#include "screens.h"
#include "sound.h"
#include "video.h"

void main(void)
{
	Video_Initialize();
	Controls_Initialize();
	Sound_Initialize();
	Screens_Initialize();
	for (;;)
		Screens_Game(Screens_Title());
}
