// The screens of the game, from start to finish.
#pragma once
#include "platform.h"

// Call once, before anything else.
void Screens_Initialize(void);

// Shows the title, loads the game behind it, and returns the chosen language.
u8 Screens_Title(void);

// Plays rounds in a language until the player presses ESC.
void Screens_Game(u8 language);
