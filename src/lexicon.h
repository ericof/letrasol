// The word lists. They live in ROM segments, packed by tools/words.py.
#pragma once
#include "platform.h"

typedef struct
{
	u8  answers_segment;
	u16 answers;
	u8  accepted_segment;
	u16 accepted; // 0 = no list: any five letters are accepted
} Lexicon;

extern const Lexicon g_Lexicons[];

// Unpacks answer number `index`, counting from 0, into five letters.
void Lexicon_GetAnswer(const Lexicon* lexicon, u16 index, u8* letters);

// Can this guess be played?
bool Lexicon_Accepts(const Lexicon* lexicon, const u8* letters);
