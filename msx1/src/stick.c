#include "stick.h"
#include "../../src/controls.h"

// The sound chip has the joysticks: bit 6 of register 15 chooses the port, and
// register 14 has a 0 for each direction or button in use.
__sfr __at(0xA0) s_Register;
__sfr __at(0xA1) s_Write;
__sfr __at(0xA2) s_Value;
#define REG_PORT  14
#define REG_SELECT 15
#define PORT_2    0x40
#define KEEP      0x80 // the kana light
#define PINS      0x0F // the buttons can only be read with these at 1

#define DIRECTIONS   0x0F
#define FIRST_REPEAT 20 // frames
#define NEXT_REPEAT  7

static const u8 s_Controls[] = { CONTROL_UP, CONTROL_DOWN, CONTROL_LEFT, CONTROL_RIGHT, CONTROL_PRESS, CONTROL_DELETE };
#define INPUTS 6

static u8 s_Held; // what the last frame saw, a 1 for each input in use
static u8 s_Repeat; // frames until a direction counts again
static volatile u8 s_Next; // the control that waits for Stick_Read

void Stick_Initialize(void)
{
	s_Held = 0xFF; // whatever is held down already does not count
	s_Repeat = FIRST_REPEAT;
	s_Next = CONTROL_NONE;
}

static u8 ReadPort(u8 port)
{
	s_Register = REG_SELECT;
	s_Write = (s_Value & KEEP) | port | PINS;
	s_Register = REG_PORT;
	return (u8)~s_Value & ((1 << INPUTS) - 1);
}

void Stick_Poll(void)
{
	u8 held = ReadPort(PORT_2) | ReadPort(0);
	u8 pressed = held & (u8)~s_Held;
	s_Held = held;
	if (pressed)
		s_Repeat = FIRST_REPEAT;
	else if (held & DIRECTIONS)
	{
		if (--s_Repeat == 0)
		{
			s_Repeat = NEXT_REPEAT;
			pressed = held & DIRECTIONS;
		}
	}
	// A mouse or nothing at all may hold opposite directions down: ignore them.
	if ((held & 3) == 3 || (held & 12) == 12)
		return;
	for (u8 i = 0; pressed; ++i, pressed >>= 1)
		if (pressed & 1)
		{
			s_Next = s_Controls[i];
			return;
		}
}

u8 Stick_Read(void)
{
	DisableInterrupt();
	u8 control = s_Next;
	s_Next = CONTROL_NONE;
	EnableInterrupt();
	return control;
}
