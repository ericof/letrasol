#include "disk.h"
#include "bios_diskrom.h"
#include "dos.h"
#include "memory.h"
#include "vdp.h"

#define NAME_LENGTH 11

// What MSX-DOS calls when a disk cannot be read. Its answers are of no use here:
// "abort" ends the program, and some disk ROMs ask for ever after an "ignore". So
// this never goes back to MSX-DOS: it returns from the MSXgl function that made
// the call, with the stack that function saved.
//
// It must stay above C000h: the disk's ROM is at 4000h while it works.
static const u8 s_HandlerCode[] =
{
	0x3E, 1,          // ld a, 1
	0x32, 0, 0,       // ld (failed), a
	0xCD, 0x6B, 0xF3, // call F36Bh: MSX-DOS puts the RAM back at 4000h
	0xED, 0x7B, 0, 0, // ld sp, (g_DOS_ErrorStack)
	0xDD, 0xE1,       // pop ix
	0xFB,             // ei
	0xC9,             // ret
};
#define FAILED_AT  3
#define STACK_AT   10
#define CODE_SIZE  sizeof(s_HandlerCode)
#define POINTER_AT (CODE_SIZE + 1) // after the byte `failed`

extern void* g_DOS_ErrorStack; // in MSXgl's dos.c, but not in its header

volatile bool g_DiskBusy;
static DOS_FCB s_File;
static volatile u8* s_Failed;
static u16 s_DosHandler;

void Disk_Initialize(u16 top)
{
	g_DiskBusy = FALSE;
	u8* handler = (u8*)(top - DISK_RESERVED);
	s_Failed = handler + CODE_SIZE;
	*s_Failed = 0;
	Mem_Copy(s_HandlerCode, handler, CODE_SIZE);
	Poke16((u16)handler + FAILED_AT, (u16)s_Failed);
	Poke16((u16)handler + STACK_AT, (u16)&g_DOS_ErrorStack);
	Poke16((u16)handler + POINTER_AT, (u16)handler);

	s_DosHandler = Peek16(M_DISKVE);
	Poke16(M_DISKVE, (u16)(handler + POINTER_AT)); // a pointer to the pointer
}

void Disk_Finalize(void)
{
	Poke16(M_DISKVE, s_DosHandler);
}

static u8 Open(const c8* name)
{
	Mem_Set(0, &s_File, sizeof(s_File));
	Mem_Copy(name, s_File.Name, NAME_LENGTH);
	*s_Failed = 0;
	u8 result = DOS_OpenFCB(&s_File);
	if (*s_Failed)
		return DISK_UNREADABLE;
	if (result != 0)
		return DISK_MISSING;
	s_File.RecordSize = 1; // so that sizes are in bytes
	s_File.RandomRecord = 0;
	return DISK_OK;
}

// Files are only read, so there is nothing to close.

static u8 Load(const c8* name, u8* to, u16 room)
{
	u8 result = Open(name);
	if (result != DISK_OK)
		return result;
	if (s_File.Size == 0 || s_File.Size > room)
		return DISK_UNREADABLE;
	// All at once: in pieces, the disk has to turn once more for each.
	u16 size = (u16)s_File.Size;
	DOS_SetTransferAddr(to);
	u16 got = DOS_RandomBlockReadFCB(&s_File, size);
	return (got == size && !*s_Failed) ? DISK_OK : DISK_UNREADABLE;
}

u8 Disk_LoadRam(const c8* name, u8* to, u16 room)
{
	g_DiskBusy = TRUE;
	u8 result = Load(name, to, room);
	g_DiskBusy = FALSE;
	return result;
}

u8 Disk_LoadVideo(const c8* name, u16 to, u16 size, u8* buffer)
{
	u8 result = Disk_LoadRam(name, buffer, size);
	if (result == DISK_OK && s_File.Size != size)
		result = DISK_UNREADABLE;
	if (result == DISK_OK)
		VDP_WriteVRAM_16K(buffer, to, size);
	return result;
}
