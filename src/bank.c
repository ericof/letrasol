#include "bank.h"

#define WINDOW_BANK    3
#define WINDOW_ADDRESS 0xA000

// The program must stay below A000h, or mapping a segment would replace code
// that is running. `make build` checks this (tools/check_rom.py).
const u8* Bank_Map(u8 segment)
{
	SET_BANK_SEGMENT(WINDOW_BANK, segment);
	return (const u8*)WINDOW_ADDRESS;
}

void Bank_Read(u8 segment, u16 offset, u8* to, u8 size)
{
	const u8* from = Bank_Map(segment) + offset;
	while (size--)
		*to++ = *from++;
}
