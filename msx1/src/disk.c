#include "disk.h"
#include "places.h"
#include "dos.h"
#include "memory.h"
#include "vdp.h"

#define NAME_LENGTH 11
#define FAILED      0xFE // from boot/loader.asm, after a disk error

static DOS_FCB s_File;

static u8 Open(const c8* name)
{
	Mem_Set(0, &s_File, sizeof(s_File));
	Mem_Copy(name, s_File.Name, NAME_LENGTH);
	u8 result = DOS_OpenFCB(&s_File);
	if (result != 0)
		return (result == FAILED) ? DISK_UNREADABLE : DISK_MISSING;
	s_File.RecordSize = 1; // so that sizes are in bytes
	s_File.RandomRecord = 0;
	return DISK_OK;
}

// Files are only read, so there is nothing to close.

u8 Disk_LoadRam(const c8* name, u8* to, u16 room)
{
	u8 result = Open(name);
	if (result != DISK_OK)
		return result;
	if (s_File.Size == 0 || s_File.Size > room)
		return DISK_UNREADABLE;

	u16 left = (u16)s_File.Size;
	if ((u16)to >= 0x8000)
	{
		// All at once: in pieces, the disk has to turn once more for each.
		DOS_SetTransferAddr(to);
		return (DOS_RandomBlockReadFCB(&s_File, left) == left) ? DISK_OK : DISK_UNREADABLE;
	}
	DOS_SetTransferAddr(PLACE_BUFFER);
	while (left)
	{
		u16 count = (left < BUFFER_ROOM) ? left : BUFFER_ROOM;
		if (DOS_RandomBlockReadFCB(&s_File, count) != count)
			return DISK_UNREADABLE;
		Mem_Copy(PLACE_BUFFER, to, count);
		to += count;
		left -= count;
	}
	return DISK_OK;
}

u8 Disk_LoadVideo(const c8* name, u16 to, u16 size)
{
	u8 result = Disk_LoadRam(name, PLACE_BUFFER, size);
	if (result == DISK_OK && s_File.Size != size)
		result = DISK_UNREADABLE;
	if (result == DISK_OK)
		VDP_WriteVRAM_16K(PLACE_BUFFER, to, size);
	return result;
}
