// Leaving the game, for good or for bad. These functions do not return.
#pragma once
#include "../../src/platform.h"

// Back to text and to MSX-DOS.
void Stop_Quit(void);

// Says what is wrong with a file (see disk.h), waits for a key, then quits.
void Stop_File(const c8* name, u8 problem);

// Says that there is too little free memory. Nothing may have been started yet.
void Stop_Memory(void);
