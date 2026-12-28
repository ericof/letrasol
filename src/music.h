// The music of data/music.toml: the melody on channel A, played as a violin,
// and the bass on channel B, played as a piano. The pieces loop.
#pragma once
#include "platform.h"

// Call once, after the video is set up and before the interrupt plays it.
// The music starts on.
void Music_Initialize(void);

// Puts one frame of music in the PSG's buffer. The sound interrupt calls it.
void Music_Update(void);

// Turns the music off, or on again from where it was.
void Music_Toggle(void);

bool Music_IsOn(void);
