#include "music.h"
#include "psg.h"
#include "../gen/music.h"

#define MELODY  0 // channel A
#define BASS    1 // channel B
#define RELEASE 2 // a note's last frames are softer, so repeated notes stay apart
#define VIBRATO 12 // frames before a held violin note starts to waver

typedef struct
{
	const u8* next; // the next note in g_Music
	u16 left; // frames to the end of the note
	u8 age; // frames since the note started, up to 255
	u8 note; // MUSIC_REST, or 1 and up
} Voice;

// Volume by frames since the note started. The last one holds.
static const u8 s_Violin[] = { 5, 7, 9, 10, 11 };
static const u8 s_Piano[] = { 12, 11, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 4 };

// The music is written in 60 Hz frames. Each interrupt is worth 5 fifths of
// one at 60 Hz and 6 at 50 Hz, so the songs last the same on both.
#define FIFTHS 5

// An MSX does not start with clean RAM: Music_Initialize sets every one of these.
static Voice s_Voice[2];
static u8 s_Piece;
static bool s_On;
static u8 s_Rate; // fifths of a 60 Hz frame for each interrupt
static u8 s_Clock; // fifths not played yet

static void StartPiece(void)
{
	const MusicPiece* piece = &g_MusicPieces[s_Piece];
	s_Voice[MELODY].next = g_Music + piece->melody;
	s_Voice[BASS].next = g_Music + piece->bass;
	for (u8 i = 0; i < 2; ++i)
	{
		s_Voice[i].left = 0;
		s_Voice[i].age = 0;
		s_Voice[i].note = MUSIC_REST;
	}
}

static void Play(u8 channel, const u8* envelope, u8 envelope_size, u8 speed)
{
	Voice* voice = &s_Voice[channel];
	u8 volume = 0;
	if (voice->left == 0)
	{
		voice->note = voice->next[0];
		voice->left = (u16)voice->next[1] * speed;
		voice->next += 2;
		voice->age = 0;
	}
	if (voice->note != MUSIC_REST)
	{
		u16 tone = g_MusicTone[voice->note - 1];
		volume = envelope[(voice->age < envelope_size) ? voice->age : envelope_size - 1];
		if (channel == MELODY && voice->age >= VIBRATO)
		{
			u8 phase = (voice->age >> 2) & 3; // up, back, down, back: about 4 Hz
			if (phase == 1)
				tone += tone >> 7;
			else if (phase == 3)
				tone -= tone >> 7;
		}
		if (voice->left <= RELEASE)
			volume -= 3;
		g_PSG_Regs[0][channel * 2] = (u8)tone;
		g_PSG_Regs[0][channel * 2 + 1] = (u8)(tone >> 8);
	}
	g_PSG_Regs[0][PSG_REG_AMP_A + channel] = volume;
	if (voice->age < 255)
		++voice->age;
	--voice->left;
}

void Music_Initialize(void)
{
	s_Piece = 0;
	s_On = TRUE;
#if (TARGET_TYPE == TYPE_DOS)
	bool pal = Peek(0x002B) & 0x80; // the MSX1 version keeps the BIOS's own note there
#else
	bool pal = (VDP_GetFrequency() == VDP_FREQ_50HZ);
#endif
	s_Rate = pal ? FIFTHS + 1 : FIFTHS;
	s_Clock = 0;
	StartPiece();
}

// One 60 Hz frame of music.
static void Step(void)
{
	// Both voices end together: make assets checks it.
	if (s_Voice[MELODY].left == 0 && s_Voice[MELODY].next[0] == MUSIC_END)
	{
		s_Piece = (s_Piece + 1) % MUSIC_PIECES;
		StartPiece();
	}
	u8 speed = g_MusicPieces[s_Piece].speed;
	Play(MELODY, s_Violin, sizeof(s_Violin), speed);
	Play(BASS, s_Piano, sizeof(s_Piano), speed);
	// Tone on and noise off for A and B. Channel C belongs to the effects.
	g_PSG_Regs[0][PSG_REG_MIXER] = (g_PSG_Regs[0][PSG_REG_MIXER] & 0xE4) | 0x18;
}

void Music_Update(void)
{
	if (!s_On)
	{
		g_PSG_Regs[0][PSG_REG_AMP_A] = 0;
		g_PSG_Regs[0][PSG_REG_AMP_B] = 0;
		return;
	}
	for (s_Clock += s_Rate; s_Clock >= FIFTHS; s_Clock -= FIFTHS)
		Step();
}

bool Music_IsOn(void)
{
	return s_On;
}

void Music_Toggle(void)
{
	s_On = !s_On;
}
