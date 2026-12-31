// SCREEN 2. Every character on the screen is different, so it works like a
// bitmap: 6144 bytes of patterns and 6144 of colours.
#pragma once
#include "../../src/platform.h"

#define VIDEO_PATTERNS    0x0000
#define VIDEO_NAMES       0x1800
#define VIDEO_SPRITES     0x1B00
#define VIDEO_COLOURS     0x2000
#define VIDEO_SHAPES      0x3800
#define VIDEO_SCREEN_SIZE 6144

// Leaves the screen off.
void Video_Initialize(void);

void Video_Show(bool on);
