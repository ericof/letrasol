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

// The number of the word that is answer `n`, from the bits that say which are.
static u16 FindAnswer(const u8* bits, u16 n)
{
	u16 word = 0;
	for (;; word += 8)
	{
		u8 answers = *bits++;
		for (u8 i = 0; answers; ++i, answers >>= 1)
			if ((answers & 1) && n-- == 0)
				return word + i;
	}
}

// Where the word `count` places further is; 0 means 256. Small, so that everything
// is in registers: a full list has thousands of words to walk over.
static const u8* Skip(const u8* at, u8 count)
{
	do
	{
		if (*at++ & TWO_BYTES)
			++at;
	} while (--count);
	return at;
}

// Adding up all the words before the answer would take a second with a full list.
// This only walks over them, and then adds up those of the answer's own pair.
void Lexicon_GetAnswer(const u8* data, u16 n, u8* letters)
{
	const u8* index = data + AT_INDEX;
	const u8* words = data + AT_WORDS;
	const u8* wanted = words;
	u16 before = FindAnswer(words + Number(index + PAIRS * 2), n);
	for (u8 blocks = (u8)(before >> 8); blocks; --blocks)
		wanted = Skip(wanted, 0);
	if ((u8)before)
		wanted = Skip(wanted, (u8)before);

	u16 pair = 0, offset = wanted - words;
	for (; Number(index + 2) <= offset; index += 2)
		++pair;

	const u8* at = words + Number(index);
	u16 value = 0;
	while (at <= wanted)
		at = Next(at, &value);

	letters[0] = (u8)(pair / ALPHABET);
	letters[1] = (u8)(pair % ALPHABET);
	letters[4] = (u8)(value % ALPHABET);
	value /= ALPHABET;
	letters[2] = (u8)(value / ALPHABET);
	letters[3] = (u8)(value % ALPHABET);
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
