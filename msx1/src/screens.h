// The screens of the game, from start to finish.
#pragma once
#include "../../src/platform.h"

// Call once, before anything else.
void Screens_Initialize(void);

// Shows the title and loads the words behind it.
void Screens_Title(void);

// Plays rounds until the player presses ESC.
void Screens_Game(void);
