#include "disk.h"
#include "places.h"
#include "dos.h"
#include "memory.h"
#include "vdp.h"

#define NAME_LENGTH 11
#define FAILED      0xFE // from boot/loader.asm, after a disk error

static DOS_FCB s_File;

u8 Disk_Open(const c8* name, u16 room, u16* size)
{
	Mem_Set(0, &s_File, sizeof(s_File));
	Mem_Copy(name, s_File.Name, NAME_LENGTH);
	u8 result = DOS_OpenFCB(&s_File);
	if (result != 0)
		return (result == FAILED) ? DISK_UNREADABLE : DISK_MISSING;
	if (s_File.Size == 0 || s_File.Size > room)
		return DISK_UNREADABLE;
	s_File.RecordSize = 1; // so that sizes are in bytes
	s_File.RandomRecord = 0;
	*size = (u16)s_File.Size;
	return DISK_OK;
}

u8 Disk_Read(u8* to, u16 count)
{
	bool low = ((u16)to < 0x8000);
	DOS_SetTransferAddr(low ? PLACE_BUFFER : to);
	if (DOS_RandomBlockReadFCB(&s_File, count) != count)
		return DISK_UNREADABLE;
	if (low)
		Mem_Copy(PLACE_BUFFER, to, count);
	return DISK_OK;
}

u8 Disk_LoadRam(const c8* name, u8* to, u16 size)
{
	u16 found;
	u8 result = Disk_Open(name, size, &found);
	if (result != DISK_OK)
		return result;
	// All at once: in pieces, the disk has to turn once more for each.
	return (found == size) ? Disk_Read(to, size) : DISK_UNREADABLE;
}

u8 Disk_LoadVideo(const c8* name, u16 to, u16 size)
{
	u8 result = Disk_LoadRam(name, PLACE_BUFFER, size);
	if (result == DISK_OK)
		VDP_WriteVRAM_16K(PLACE_BUFFER, to, size);
	return result;
}
