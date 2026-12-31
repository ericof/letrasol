#include "lexicon.h"

#define ALPHABET       27
#define PAIRS          (ALPHABET * ALPHABET) // the first two letters of a word
#define REFUSE_UNKNOWN 0x01
#define TWO_BYTES      0x80

// Where things are in the file.
#define AT_FLAGS   2
#define AT_ANSWERS 5
#define AT_INDEX   7
#define AT_WORDS   (AT_INDEX + (PAIRS + 1) * 2)

// Low byte first.
static u16 Number(const u8* at)
{
	return at[0] | ((u16)at[1] << 8);
}

// Adds the difference stored at `at` to `value`. Returns where the next one is.
static const u8* Next(const u8* at, u16* value)
{
	u8 step = *at++;
	if (step & TWO_BYTES)
		*value += ((u16)(step & ~TWO_BYTES) << 8) | *at++;
	else
		*value += step;
	return at;
}

u16 Lexicon_Answers(const u8* data)
{
	return Number(data + AT_ANSWERS);
}

void Lexicon_GetAnswer(const u8* data, u16 n, u8* letters)
{
	const u8* index = data + AT_INDEX;
	const u8* at = data + AT_WORDS;
	const u8* bits = at + Number(index + PAIRS * 2);
	u8 mask = 1;

	for (u16 pair = 0; pair < PAIRS; ++pair)
	{
		index += 2;
		const u8* end = data + AT_WORDS + Number(index);
		u16 value = 0;
		while (at != end)
		{
			at = Next(at, &value);
			if ((*bits & mask) && n-- == 0)
			{
				letters[0] = (u8)(pair / ALPHABET);
				letters[1] = (u8)(pair % ALPHABET);
				letters[4] = (u8)(value % ALPHABET);
				value /= ALPHABET;
				letters[2] = (u8)(value / ALPHABET);
				letters[3] = (u8)(value % ALPHABET);
				return;
			}
			mask = (u8)(mask << 1);
			if (mask == 0)
			{
				mask = 1;
				++bits;
			}
		}
	}
}

bool Lexicon_Accepts(const u8* data, const u8* letters)
{
	if (!(data[AT_FLAGS] & REFUSE_UNKNOWN))
		return TRUE;

	const u8* index = data + AT_INDEX + (letters[0] * ALPHABET + letters[1]) * 2;
	const u8* at = data + AT_WORDS + Number(index);
	const u8* end = data + AT_WORDS + Number(index + 2);
	u16 wanted = (letters[2] * ALPHABET + letters[3]) * ALPHABET + letters[4];
	u16 value = 0;
	while (at != end)
	{
		at = Next(at, &value);
		if (value >= wanted) // they are in order
			return value == wanted;
	}
	return FALSE;
}
