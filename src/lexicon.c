#include "lexicon.h"
#include "bank.h"
#include "rules.h"

#define ALPHABET          27
#define PACKED_SIZE       3
#define WORDS_PER_SEGMENT 2730 // 8192 / 3: no word is split between segments

static void ReadPacked(u8 segment, u16 index, u8* packed)
{
	while (index >= WORDS_PER_SEGMENT)
	{
		index -= WORDS_PER_SEGMENT;
		++segment;
	}
	Bank_Read(segment, index * PACKED_SIZE, packed, PACKED_SIZE);
}

// Packing treats the word as a base-27 number, most significant byte first.
static void Pack(const u8* letters, u8* packed)
{
	packed[0] = packed[1] = packed[2] = 0;
	for (u8 i = 0; i < WORD_LENGTH; ++i)
	{
		u16 carry = letters[i];
		for (u8 b = PACKED_SIZE; b-- > 0; )
		{
			carry += (u16)packed[b] * ALPHABET;
			packed[b] = (u8)carry;
			carry >>= 8;
		}
	}
}

void Lexicon_GetAnswer(const Lexicon* lexicon, u16 index, u8* letters)
{
	u8 packed[PACKED_SIZE];
	ReadPacked(lexicon->answers_segment, index, packed);

	// Long division by 27, one byte at a time: the remainder is the last letter.
	for (u8 i = WORD_LENGTH; i-- > 0; )
	{
		u16 rest = 0;
		for (u8 b = 0; b < PACKED_SIZE; ++b)
		{
			rest = (rest << 8) | packed[b];
			packed[b] = (u8)(rest / ALPHABET);
			rest %= ALPHABET;
		}
		letters[i] = (u8)rest;
	}
}

bool Lexicon_Accepts(const Lexicon* lexicon, const u8* letters)
{
	if (lexicon->accepted == 0)
		return TRUE;

	u8 wanted[PACKED_SIZE], found[PACKED_SIZE];
	Pack(letters, wanted);

	u16 low = 0, high = lexicon->accepted;
	while (low < high)
	{
		u16 middle = low + ((high - low) >> 1);
		ReadPacked(lexicon->accepted_segment, middle, found);

		u8 b = 0;
		while (b < PACKED_SIZE && wanted[b] == found[b])
			++b;
		if (b == PACKED_SIZE)
			return TRUE;
		if (wanted[b] < found[b])
			high = middle;
		else
			low = middle + 1;
	}
	return FALSE;
}
