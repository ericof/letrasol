// The screen interrupt: tiles, keyboard, joysticks, music and effects. The music is
// src/music.c, on channels A and B, and MSXgl's ayFX plays the effects on C.
#pragma once
#include "../../src/platform.h"
#include "../../gen/sfx.h"

// Call once, after the music is at PLACE_MUSIC. It takes the interrupt.
void Sound_Initialize(void);

// Starts an effect (SFX_...). It gives way only to one that matters as much or more.
void Sound_Play(u8 effect);

// The disk stops the interrupt, and would leave a note hanging: mute before using
// it. The music goes on from where it was.
void Sound_Mute(void);
void Sound_Unmute(void);
