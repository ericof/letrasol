// Files, through the kernel in boot/loader.asm. The disk stops the
// interrupts, and music and animation with them: never read during a round.
//
// A name is as the directory has it: 8 and 3 characters, filled with spaces.
#pragma once
#include "../../src/platform.h"

enum { DISK_OK, DISK_MISSING, DISK_UNREADABLE };

// Opens a file of up to `room` bytes, and gives its size. There is nothing to close
// after reading.
u8 Disk_Open(const c8* name, u16 room, u16* size);

// Reads the next bytes of the open file. Below 8000h they go through PLACE_BUFFER,
// and `count` is at most BUFFER_ROOM.
u8 Disk_Read(u8* to, u16 count);

// Reads a whole file, of exactly `size` bytes.
u8 Disk_LoadRam(const c8* name, u8* to, u16 size);

// Writes a file, in place of one with the same name.
u8 Disk_Save(const c8* name, const u8* from, u16 size);

// Like Disk_LoadRam, into video memory, through PLACE_BUFFER.
u8 Disk_LoadVideo(const c8* name, u16 to, u16 size);
