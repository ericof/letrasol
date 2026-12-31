// LETRASOL for MSX1: 64 KB of RAM, a disk drive and MSX-DOS 1.
#include "disk.h"
#include "stop.h"
#include "video.h"
#include "bios_var.h"
#include "dos.h"
#include "memory.h"
#include "system.h"

// The end of the 49 KB of the memory budget, which start at 0100h.
#define MEMORY_NEEDED (0x0100 + 49 * 1024u)
#define WORDS_ROOM    (22 * 1024u)

// After the program and its variables: the words, then the day colours of the
// game's picture. Those are needed only during a round, so until then their
// place is the buffer for loading pictures.
static u8* s_Words;
static u8* s_Day;

static void LoadVideo(const c8* name, u16 to)
{
	u8 result = Disk_LoadVideo(name, to, VIDEO_SCREEN_SIZE, s_Day);
	if (result != DISK_OK)
		Stop_File(name, result);
}

static void LoadWords(const c8* name)
{
	u8 result = Disk_LoadRam(name, s_Words, WORDS_ROOM);
	if (result != DISK_OK)
		Stop_File(name, result);
}

static void WaitKey(void)
{
	// Not through MSX-DOS: its cursor would leave marks on the picture.
	while (g_GETPNT == g_PUTPNT)
		Halt();
}

void main(void)
{
	u16 top = DOS_TPAUpperAddr;
	if (top < MEMORY_NEEDED)
		Stop_Memory();
	Disk_Initialize(top);
	s_Words = (u8*)Mem_GetHeapAddress();
	s_Day = s_Words + WORDS_ROOM;

	Video_Initialize();
	LoadVideo("TITLE   PAT", VIDEO_PATTERNS);
	LoadVideo("TITLE   COL", VIDEO_COLOURS);
	Video_Show(TRUE);
	LoadWords("WORDS   EN ");

	WaitKey();
	Stop_Quit();
}
