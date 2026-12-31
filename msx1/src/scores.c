#include "scores.h"
#include "disk.h"
#include "places.h"
#include "memory.h"
#include "../gen/text.h"

typedef struct
{
	Stats stats;
	u16 wins_by_guesses[MAX_GUESSES]; // for the chart in docs/roadmap.md
} Score;

typedef struct
{
	u8 mark[4]; // of a file of this kind, and its version
	Score scores[LANG_COUNT];
	u8 sum; // of all the bytes before it
} File;

static const u8 s_Mark[4] = { 'L', 'S', 'C', 1 };
static const c8 s_Name[] = "LETRASOLSCO";
#define FILE ((File*)PLACE_BUFFER)

static Score s_Scores[LANG_COUNT];
static bool s_Changed;

static u8 Sum(void)
{
	const u8* at = PLACE_BUFFER;
	u8 sum = 0;
	for (u8 i = sizeof(File) - 1; i; --i)
		sum += *at++;
	return sum;
}

static bool Read(void)
{
	if (Disk_LoadRam(s_Name, PLACE_BUFFER, sizeof(File)) != DISK_OK)
		return FALSE;
	for (u8 i = 0; i < sizeof(s_Mark); ++i)
		if (FILE->mark[i] != s_Mark[i])
			return FALSE;
	return FILE->sum == Sum();
}

void Scores_Load(void)
{
	s_Changed = FALSE;
	if (Read())
		Mem_Copy(FILE->scores, s_Scores, sizeof(s_Scores));
	else
		Mem_Set(0, s_Scores, sizeof(s_Scores));
}

void Scores_Record(u8 language, bool won, u8 guesses)
{
	Score* score = &s_Scores[language];
	Rules_Record(&score->stats, won);
	if (won)
		++score->wins_by_guesses[guesses - 1];
	s_Changed = TRUE;
}

const Stats* Scores_Get(u8 language)
{
	return &s_Scores[language].stats;
}

bool Scores_Save(void)
{
	if (!s_Changed)
		return TRUE;
	Mem_Copy(s_Mark, FILE->mark, sizeof(s_Mark));
	Mem_Copy(s_Scores, FILE->scores, sizeof(s_Scores));
	FILE->sum = Sum();
	if (Disk_Save(s_Name, PLACE_BUFFER, sizeof(File)) != DISK_OK)
		return FALSE;
	s_Changed = FALSE;
	return TRUE;
}
