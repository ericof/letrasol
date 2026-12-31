// The scenery of a round: night after a loss, the sea, and the confetti of a win.
#pragma once
#include "../../src/platform.h"

// Call once GAME.DAY and NIGHT.TAB are in memory. It is day.
void Scene_Initialize(void);

// Night falls line by line, around the tiles and the result panel. 96 frames.
void Scene_Night(void);

// Day comes back the same way. Returns at once if it is day.
void Scene_Day(void);

void Scene_StartConfetti(void);
void Scene_StopConfetti(void);

// Moves the sea, the stars and the confetti. Call it as often as you can while
// waiting: it returns at once when nothing is due.
void Scene_Update(void);
