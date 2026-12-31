#include "disk.h"
#include "places.h"
#include "video.h"
#include "dos.h"
#include "memory.h"

#define NAME_LENGTH 11
#define FAILED      0xFE // from boot/loader.asm, after a disk error

static DOS_FCB s_File;

static void Name(const c8* name)
{
	Mem_Set(0, &s_File, sizeof(s_File));
	Mem_Copy(name, s_File.Name, NAME_LENGTH);
}

static void StartAtFirstByte(void)
{
	s_File.RecordSize = 1; // so that sizes are in bytes
	s_File.RandomRecord = 0;
}

u8 Disk_Open(const c8* name, u16 room, u16* size)
{
	Name(name);
	u8 result = DOS_OpenFCB(&s_File);
	if (result != 0)
		return (result == FAILED) ? DISK_UNREADABLE : DISK_MISSING;
	if (s_File.Size == 0 || s_File.Size > room)
		return DISK_UNREADABLE;
	StartAtFirstByte();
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

u8 Disk_Save(const c8* name, const u8* from, u16 size)
{
	// Over the file that is there: a new one takes three times as long.
	u16 found;
	if (Disk_Open(name, size, &found) != DISK_OK || found != size)
	{
		Name(name);
		if (DOS_CreateFCB(&s_File) != 0)
			return DISK_UNREADABLE;
		StartAtFirstByte();
	}
	DOS_SetTransferAddr((void*)from);
	if (DOS_RandomBlockWriteFCB(&s_File, size) != 0)
		return DISK_UNREADABLE;
	return (DOS_CloseFCB(&s_File) == 0) ? DISK_OK : DISK_UNREADABLE;
}

u8 Disk_LoadVideo(const c8* name, u16 to, u16 size)
{
	u8 result = Disk_LoadRam(name, PLACE_BUFFER, size);
	if (result == DISK_OK)
		Video_Write(PLACE_BUFFER, to, size);
	return result;
}
