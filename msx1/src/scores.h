// The statistics of each language, kept in LETRASOL.SCO on the disk.
#pragma once
#include "../../src/platform.h"
#include "../../src/rules.h"

// Reads the file. Without one, or with a damaged one, everything starts at 0.
void Scores_Load(void);

// Adds a finished round. `guesses` is how many a win took.
void Scores_Record(u8 language, bool won, u8 guesses);

const Stats* Scores_Get(u8 language);

// Writes the file if something is new. Returns FALSE if the disk does not take it.
// Uses PLACE_BUFFER.
bool Scores_Save(void);
