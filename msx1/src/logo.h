// The title's animation, as docs/design/title-animation.gif shows it: two tiles of
// LETRA flip to green, SOL shines, then turns to moonlight as LETRA goes grey, and
// it all comes back.
#pragma once
#include "../../src/platform.h"

// Keeps the patterns of the LETRA tiles, from TITLE.PAT at `patterns`. They stay at
// PLACE_KEYS while the title is on the screen.
void Logo_Initialize(const u8* patterns);

// Call it as often as you can: it moves on when a tick is due.
void Logo_Update(void);
