// The words of one language, in memory, as tools/build_msx1.py packs them: see
// pack_words there. Plain C: no MSX, no disk, no globals.
#pragma once
#include "../../src/platform.h"

// How many answers there are.
u16 Lexicon_Answers(const u8* data);

// Unpacks answer number `n`, counting from 0, into five letters. `n` must be
// below Lexicon_Answers.
void Lexicon_GetAnswer(const u8* data, u16 n, u8* letters);

// Can this guess be played? Always, when the list has only answers.
bool Lexicon_Accepts(const u8* data, const u8* letters);
