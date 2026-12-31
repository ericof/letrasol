// The screen interrupt. For now it only watches the keys; the sound comes with
// phase 7 of docs/msx1-plan.md.
#pragma once
#include "../../src/platform.h"

// Call it after Controls_Initialize.
void Sound_Initialize(void);

// Gives the interrupt back to MSX-DOS. Call it before leaving the program.
void Sound_Finalize(void);
