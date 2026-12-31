// Reading files under MSX-DOS 1. The disk stops the interrupts, and music and
// animation with them: never read during a round.
//
// A name is as the directory has it: 8 and 3 characters, filled with spaces.
#pragma once
#include "../../src/platform.h"

enum { DISK_OK, DISK_MISSING, DISK_UNREADABLE };

// The top of memory: the stack, and below it what answers the disk errors. The
// game's data ends before that.
#define DISK_RESERVED (512 + 32)

// TRUE while a file is being read. The interrupt must then be short: if it is not,
// the disk misses the next sector, and each one costs a whole turn.
extern volatile bool g_DiskBusy;

// Takes over the disk errors, so that MSX-DOS does not write on the screen.
// `top` is the end of the free memory, and must be above C000h + DISK_RESERVED.
void Disk_Initialize(u16 top);

// Gives the disk errors back to MSX-DOS. Call it before leaving the program.
void Disk_Finalize(void);

// Reads a whole file, of up to `room` bytes.
u8 Disk_LoadRam(const c8* name, u8* to, u16 room);

// Reads a file of exactly `size` bytes into video memory, through a buffer of
// that size.
u8 Disk_LoadVideo(const c8* name, u16 to, u16 size, u8* buffer);
