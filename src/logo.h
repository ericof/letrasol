// The title's animation, as docs/design/title-animation.gif shows it: two LETRA
// tiles flip to green, SOL glows, night falls as every tile flips to grey, and
// day comes back. It loops for as long as the title is on the screen.
#pragma once
#include "platform.h"

// Made by tools/build_assets.py: where each tile is in the logo picture.
extern const u8 g_LogoSlot[];

// Starts from the picture in the ROM. Needs the logo on its page.
void Logo_Start(void);

// Call it as often as you can: it moves on when a tick is due and returns
// at once otherwise, so the menu still answers.
void Logo_Update(void);

// Puts back the day palette, whatever the animation was doing.
void Logo_Stop(void);
