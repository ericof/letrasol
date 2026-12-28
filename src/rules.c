#include "rules.h"

// Two passes. Correct letters claim their place first; only then can a letter be
// "misplaced", and each letter of the answer is claimed once. That is what makes
// words with repeated letters come out right.
bool Rules_Score(const u8* guess, const u8* answer, u8* marks)
{
	bool claimed[WORD_LENGTH];
	u8 correct = 0;

	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		claimed[i] = (guess[i] == answer[i]);
		marks[i] = claimed[i] ? MARK_CORRECT : MARK_ABSENT;
		if (claimed[i])
			++correct;
	}

	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		if (marks[i] == MARK_CORRECT)
			continue;
		for (u8 j = 0; j < WORD_LENGTH; ++j)
		{
			if (!claimed[j] && guess[i] == answer[j])
			{
				claimed[j] = TRUE;
				marks[i] = MARK_MISPLACED;
				break;
			}
		}
	}
	return correct == WORD_LENGTH;
}

void Rules_MarkKeys(u8* keys, const u8* guess, const u8* marks)
{
	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		u8* key = &keys[guess[i]];
		if (marks[i] > *key)
			*key = marks[i];
	}
}

void Rules_Record(Stats* stats, bool won)
{
	++stats->played;
	if (!won)
	{
		stats->streak = 0;
		return;
	}
	++stats->wins;
	if (stats->streak < 255)
		++stats->streak;
	if (stats->streak > stats->best)
		stats->best = stats->streak;
}
