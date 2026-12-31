// The joysticks, in either port. They give the same controls as the keyboard:
// directions, CONTROL_PRESS for the first button and CONTROL_DELETE for the second.
#pragma once
#include "../../src/platform.h"

// Call once, before the interrupt runs.
void Stick_Initialize(void);

// Reads the ports. The screen interrupt calls it every frame.
void Stick_Poll(void);

// Returns CONTROL_NONE when nothing new was pressed. A direction held down repeats.
u8 Stick_Read(void);
