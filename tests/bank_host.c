// Stands in for src/bank.c when the tests run on a normal computer.
#include "../src/bank.h"

typedef void (*Reader)(u8 segment, u16 offset, u8* to, u8 size);
static Reader s_Reader;

void Host_SetReader(Reader reader) { s_Reader = reader; }

void Bank_Read(u8 segment, u16 offset, u8* to, u8 size) { s_Reader(segment, offset, to, size); }
