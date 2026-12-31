// Reading files, through the kernel in boot/loader.asm. The disk stops the
// interrupts, and music and animation with them: never read during a round.
//
// A name is as the directory has it: 8 and 3 characters, filled with spaces.
#pragma once
#include "../../src/platform.h"

enum { DISK_OK, DISK_MISSING, DISK_UNREADABLE };

// Reads a whole file, of up to `room` bytes. Below 8000h it goes through
// PLACE_BUFFER, in pieces.
u8 Disk_LoadRam(const c8* name, u8* to, u16 room);

// Reads a file of exactly `size` bytes into video memory, through PLACE_BUFFER.
u8 Disk_LoadVideo(const c8* name, u16 to, u16 size);
