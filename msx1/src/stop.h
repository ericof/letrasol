// When the game cannot go on.
#pragma once
#include "../../src/platform.h"

// Back to text. Says what is wrong with a file (see disk.h), waits for a key,
// then starts the computer again. Does not return.
void Stop_File(const c8* name, u8 problem);
