#include "controls.h"
#include "music.h"
#include "../gen/atlas.h"

// Accented characters of the international MSX set, and their plain letter.
// Without this, an accented key on a local keyboard would do nothing.
static const u8 s_Accented[] =
{
	0x80, 'C', 0x87, 'C', // Ç ç
	0x83, 'A', 0x84, 'A', 0x85, 'A', 0x86, 'A', 0x8E, 'A', 0xA0, 'A', 0xB0, 'A', 0xB1, 'A',
	0x82, 'E', 0x88, 'E', 0x89, 'E', 0x8A, 'E', 0x90, 'E',
	0x8B, 'I', 0x8C, 'I', 0x8D, 'I', 0xA1, 'I', 0xB2, 'I', 0xB3, 'I',
	0x93, 'O', 0x94, 'O', 0x95, 'O', 0x99, 'O', 0xA2, 'O', 0xB4, 'O', 0xB5, 'O',
	0x81, 'U', 0x96, 'U', 0x97, 'U', 0x9A, 'U', 0xA3, 'U', 0xB6, 'U', 0xB7, 'U',
	0
};

// The BIOS repeats a key that is held down, so a letter held a little too long
// would be typed several times. A character only counts when the keyboard
// matrix shows a new key press for it. The interrupt that puts a character in
// the buffer also updates NEWKEY, but the character may come a frame later.
#define MATRIX_ROWS  11
#define MODIFIER_ROW 6 // SHIFT, CTRL, GRAPH, CAPS, CODE, F1 to F3: no character of their own
#define MAX_PRESSES  40 // the size of the BIOS buffer
#define PRESS_FRAMES 3 // how long a character may come after its key press
#define KEY_F1       0x20 // in the modifier row. M would be a letter of a guess.
#define KEY_F2       0x40

static u8 s_Matrix[MATRIX_ROWS]; // the rows as Controls_Poll last saw them
static u8 s_Presses; // keys pressed since the last character was taken
static u8 s_PressTime; // the low byte of JIFFY at the last press
static bool s_Music; // F1 was pressed
static bool s_About; // F2 was pressed

#if (TARGET_TYPE == TYPE_DOS)
// The MSX1 version has RAM in place of the BIOS, and cannot call it directly.
static u8 TakeCharacter(void)
{
	const volatile c8* at = g_GETPNT;
	u8 c = *at++;
	g_GETPNT = (at == (const c8*)(M_KEYBUF + MAX_PRESSES)) ? (const c8*)M_KEYBUF : at;
	return c;
}

void Controls_CatchUp(void)
{
	DisableInterrupt();
	Controls_Poll();
	u8 waiting = (u8)((u8)(u16)g_PUTPNT - (u8)(u16)g_GETPNT);
	s_Presses = (waiting > MAX_PRESSES) ? waiting + MAX_PRESSES : waiting; // the buffer is a ring
	s_PressTime = (u8)g_JIFFY;
	EnableInterrupt();
}
#else
	#define TakeCharacter BIOS_HasCharacter
#endif

void Controls_Initialize(void)
{
	for (u8 row = 0; row < MATRIX_ROWS; ++row)
		s_Matrix[row] = g_NEWKEY[row]; // a key already down is not a new press
	s_Presses = 0;
	s_PressTime = 0;
	s_Music = FALSE;
	s_About = FALSE;
}

void Controls_Poll(void)
{
	for (u8 row = 0; row < MATRIX_ROWS; ++row)
	{
		u8 now = g_NEWKEY[row];
		u8 pressed = s_Matrix[row] & (u8)~now; // a bit is 0 while its key is down
		s_Matrix[row] = now;
		if (row == MODIFIER_ROW)
		{
			if (pressed & KEY_F1)
				s_Music = TRUE;
			if (pressed & KEY_F2)
				s_About = TRUE;
			continue;
		}
		for (; pressed; pressed &= pressed - 1) // one per bit set
		{
			if (s_Presses < MAX_PRESSES)
				++s_Presses;
			s_PressTime = (u8)g_JIFFY;
		}
	}
}

u8 Controls_Read(void)
{
	// The interrupt changes all of this, so read and change it with the
	// interrupt off. Polling here too catches a character that came before the
	// interrupt saw its press.
	DisableInterrupt();
	Controls_Poll();
	bool waiting = (g_PUTPNT != g_GETPNT), counts = FALSE;
	bool music = s_Music, about = s_About;
	s_Music = s_About = FALSE;
	if (waiting && s_Presses && !about) // the character waits for the next call
	{
		--s_Presses;
		counts = TRUE;
	}
	// Presses that typed nothing: an accent key, STOP... C-BIOS can show a
	// key down a frame before its character, so give the character time.
	else if (!waiting && (u8)((u8)g_JIFFY - s_PressTime) > PRESS_FRAMES)
		s_Presses = 0;
	EnableInterrupt();

	if (music) // on every screen, so it is handled here
		Music_Toggle();
	if (about) // the characters F2 may type are dropped as repeats
		return CONTROL_ABOUT;
	if (!waiting)
		return CONTROL_NONE;
	u8 c = TakeCharacter();
	if (!counts)
		return CONTROL_NONE; // a repeat

	switch (c)
	{
	case 13:             return CONTROL_ENTER;
	case 8: case 127:    return CONTROL_DELETE;
	case 30:             return CONTROL_UP;
	case 31:             return CONTROL_DOWN;
	case 29:             return CONTROL_LEFT;
	case 28:             return CONTROL_RIGHT;
	case 27:             return CONTROL_ESCAPE;
	case '1': case '2': case '3': return CONTROL_DIGIT_1 + (c - '1');
	case 0xA4: case 0xA5: return LETTER_N_TILDE; // ñ Ñ
#if (TARGET_TYPE == TYPE_DOS)
	case ' ':            return CONTROL_PRESS;
#endif
	}

	if (c >= 0x80)
	{
		const u8* entry = s_Accented;
		while (*entry && *entry != c)
			entry += 2;
		if (*entry == 0)
			return CONTROL_NONE;
		c = entry[1];
	}
	if (c >= 'a' && c <= 'z')
		c -= 'a' - 'A';
	if (c < 'A' || c > 'Z')
		return CONTROL_NONE;

	c -= 'A';
	return (c >= LETTER_N_TILDE) ? c + 1 : c; // Ñ sits between N and O
}
