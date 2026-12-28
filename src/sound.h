// Sound effects, played by MSXgl's ayFX player on the PSG's channel C, over
// the music (src/music.c) on A and B. The screen interrupt moves both on, so
// nothing the game does can delay them.
#pragma once
#include "platform.h"
#include "../gen/sfx.h"

// Call once, before anything else. It takes the screen interrupt's hook.
void Sound_Initialize(void);

// Starts an effect (SFX_...). One plays at a time, and it gives way only to
// an effect that matters as much or more.
void Sound_Play(u8 effect);
