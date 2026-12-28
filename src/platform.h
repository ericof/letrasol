// The few types the portable code needs. On the MSX they come from MSXgl; the
// tests in tests/ compile rules.c and lexicon.c with the host's own compiler.
#pragma once

#ifdef __SDCC
	#include "msxgl.h"
#else
	#include <stdbool.h>
	#include <stdint.h>
	typedef uint8_t u8;
	typedef uint16_t u16;
	#define TRUE  1
	#define FALSE 0
#endif
