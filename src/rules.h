// The rules of the game. Plain C: no MSX, no screen, no globals.
#pragma once
#include "platform.h"

#define WORD_LENGTH 5
#define MAX_GUESSES 6

// From worst to best, so that the keyboard can keep the highest.
enum { MARK_NONE, MARK_ABSENT, MARK_MISPLACED, MARK_CORRECT };

typedef struct
{
	u16 played;
	u16 wins;
	u8  streak;
	u8  best;
} Stats;

// Marks each letter of `guess` against `answer`. Returns TRUE if it is the answer.
bool Rules_Score(const u8* guess, const u8* answer, u8* marks);

// Updates the best mark known for each letter. `keys` has one entry per letter.
void Rules_MarkKeys(u8* keys, const u8* guess, const u8* marks);

// Adds a finished round to the statistics.
void Rules_Record(Stats* stats, bool won);
