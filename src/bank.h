// Access to data in ROM segments, through a window at A000h-BFFFh (bank 3).
#pragma once
#include "platform.h"

// Copies `size` bytes from a segment to RAM. The bytes must not cross its end.
void Bank_Read(u8 segment, u16 offset, u8* to, u8 size);

// Maps a segment and returns its address. Valid until the next Bank_ call.
const u8* Bank_Map(u8 segment);
