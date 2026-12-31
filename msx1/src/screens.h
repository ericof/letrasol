// The screens of the game, from start to finish.
#pragma once
#include "../../src/platform.h"

// Call once, before anything else.
void Screens_Initialize(void);

// Shows the title until a language is chosen, then loads its words. Returns LANG_...
u8 Screens_Title(void);

// Plays rounds until the player presses ESC.
void Screens_Game(u8 language);
