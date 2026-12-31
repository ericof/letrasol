#include "screens.h"
#include "board.h"
#include "lexicon.h"
#include "places.h"
#include "stop.h"
#include "video.h"
#include "../gen/text.h"
#include "../../src/controls.h"
#include "../../src/rules.h"

// RAM is not clean at power-on: every static variable is set in
// Screens_Initialize, even to zero.
static Stats s_Stats; // kept until the game ends
static u16 s_Random;
static u8 s_Credit; // the line at the bottom of the title

// The languages come in phase 5 of docs/msx1-plan.md.
#define LANGUAGE LANG_EN

void Screens_Initialize(void)
{
	s_Random = g_JIFFY;
	s_Credit = (u8)g_JIFFY % CREDIT_COUNT; // how long the disk took to start
	s_Stats.played = s_Stats.wins = 0;
	s_Stats.streak = s_Stats.best = 0;
}

static void LoadVideo(const c8* name, u16 to)
{
	u8 result = Disk_LoadVideo(name, to, VIDEO_SCREEN_SIZE, PLACE_DAY);
	Controls_CatchUp();
	if (result != DISK_OK)
		Stop_File(name, result);
}

static void LoadRam(const c8* name, u8* to, u16 room)
{
	u8 result = Disk_LoadRam(name, to, room);
	Controls_CatchUp();
	if (result != DISK_OK)
		Stop_File(name, result);
}

static u8 CentredX(const u8* text, u8 glyph_width)
{
	return 128 - (Video_TextLength(text) * glyph_width) / 2;
}

//-----------------------------------------------------------------------------
// Title
//-----------------------------------------------------------------------------

bool Screens_Title(void)
{
	if (++s_Credit == CREDIT_COUNT)
		s_Credit = 0;
	Video_Show(FALSE);
	Video_HideCursor();
	LoadVideo("TITLE   PAT", VIDEO_PATTERNS);
	LoadVideo("TITLE   COL", VIDEO_COLOURS);
	const u8* line = g_Credits[s_Credit];
	Video_Text(CentredX(line, SMALL_W), (u8)CREDIT_Y, line, COLOUR_GREY);
	Video_Show(TRUE);
	LoadRam("WORDS   EN ", PLACE_WORDS, WORDS_ROOM);

	for (;;)
	{
		++s_Random; // how long the player takes is our source of chance
		switch (Controls_Read())
		{
		case CONTROL_ENTER:
		case CONTROL_DIGIT_1: return TRUE;
		case CONTROL_ESCAPE:  return FALSE;
		}
	}
}

//-----------------------------------------------------------------------------
// Game
//-----------------------------------------------------------------------------

static const u8 s_Sunny[] =
{
	COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE,
	COLOUR_LYELLOW, COLOUR_LYELLOW, COLOUR_LYELLOW, COLOUR_LYELLOW,
	COLOUR_DYELLOW, COLOUR_DYELLOW, COLOUR_DYELLOW, COLOUR_DYELLOW,
};
static const u8 s_Moonlit[] =
{
	COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE, COLOUR_WHITE,
	COLOUR_GREY, COLOUR_GREY, COLOUR_GREY, COLOUR_GREY, COLOUR_GREY, COLOUR_GREY, COLOUR_GREY,
};

// Marsaglia's 16-bit xorshift. It never leaves 0, so 0 is avoided.
static u16 Random(void)
{
	s_Random ^= g_JIFFY;
	if (s_Random == 0)
		s_Random = 1;
	s_Random ^= s_Random << 7;
	s_Random ^= s_Random >> 9;
	s_Random ^= s_Random << 8;
	return s_Random;
}

static void DrawCount(u8 glyph, u8 ink)
{
	u8 text[4] = { glyph, GLYPH_SLASH, GLYPH_DIGIT_0 + MAX_GUESSES, GLYPH_END };
	Video_Text(230, 5, text, ink);
}

// Waits for a guess that can be played, drawing what is typed.
// Returns FALSE if the player pressed ESC.
static bool ReadGuess(u8 row, u8* guess)
{
	u8 length = 0;
	bool message = FALSE;

	Board_ShowCursor(row, 0);
	for (;;)
	{
		u8 control = Controls_Read();
		++s_Random;
		if (control == CONTROL_NONE)
			continue;
		if (message) // it covers the row: put the letters back
		{
			Board_DrawTyped(row, guess, length);
			Board_ShowCursor(row, length);
			message = FALSE;
		}

		if (control == CONTROL_ESCAPE)
			return FALSE;
		if (control == CONTROL_DELETE && length > 0)
		{
			--length;
			Board_DrawCell(row, length, 0, TILE_EMPTY);
			Board_ShowCursor(row, length);
		}
		else if (CONTROL_IS_LETTER(control) && length < WORD_LENGTH)
		{
			guess[length] = control;
			Board_DrawCell(row, length, control, TILE_TYPED);
			++length;
			Board_ShowCursor(row, length);
		}
		else if (control == CONTROL_ENTER)
		{
			u8 problem = TEXT_COUNT;
			if (length < WORD_LENGTH)
				problem = TEXT_SHORT;
			else if (!Lexicon_Accepts(PLACE_WORDS, guess))
				problem = TEXT_UNKNOWN;
			if (problem == TEXT_COUNT)
				return TRUE;
			Board_ShowMessage(row, g_Text[LANGUAGE][problem]);
			message = TRUE;
		}
	}
}

static u8* AppendText(u8* to, const u8* text)
{
	while (*text != GLYPH_END)
		*to++ = *text++;
	return to;
}

static u8* AppendNumber(u8* to, u16 value)
{
	u8 digits[5], count = 0;
	do
	{
		digits[count++] = value % 10;
		value /= 10;
	} while (value);
	while (count)
		*to++ = GLYPH_DIGIT_0 + digits[--count];
	return to;
}

// The last line of the panel. Draw it before the line above it: a text clears the
// lines where its accents would go.
static void DrawAgain(u8 y)
{
	const u8* again = g_Text[LANGUAGE][TEXT_AGAIN];
	Video_Text(CentredX(again, SMALL_W), y, again, COLOUR_WHITE);
}

static void ShowWin(void)
{
	const u8* const* texts = g_Text[LANGUAGE];
	u8 line[40];
	u8* end = AppendText(line, texts[TEXT_WINS]);
	*end++ = GLYPH_SPACE;
	end = AppendNumber(end, s_Stats.wins);
	*end++ = GLYPH_SPACE;
	*end++ = GLYPH_SPACE;
	*end++ = GLYPH_SPACE;
	end = AppendText(end, texts[TEXT_STREAK]);
	*end++ = GLYPH_SPACE;
	end = AppendNumber(end, s_Stats.streak);
	*end = GLYPH_END;

	Board_ShowPanel(26, COLOUR_GREEN);
	DrawAgain(183);
	Video_BigText(CentredX(texts[TEXT_WON], BIG_W) + 1, 155, texts[TEXT_WON], s_Sunny);
	Video_Text(CentredX(line, SMALL_W), 174, line, COLOUR_DYELLOW);
}

static void ShowLoss(const u8* answer)
{
	const u8* const* texts = g_Text[LANGUAGE];
	Board_ShowPanel(27, COLOUR_GREY);
	DrawAgain(182);
	Video_BigText(33, 156, texts[TEXT_LOST], s_Moonlit);
	Video_Text(32, 173, texts[TEXT_ANSWER], COLOUR_GREY);
	Board_ShowAnswer(answer);
}

// Plays one round. Returns FALSE if the player wants to leave.
static bool PlayRound(void)
{
	u8 answer[WORD_LENGTH], guess[WORD_LENGTH], marks[WORD_LENGTH];
	u8 keys[LETTER_COUNT];
	bool won = FALSE;

	for (u8 i = 0; i < LETTER_COUNT; ++i)
		keys[i] = MARK_NONE;
	Lexicon_GetAnswer(PLACE_WORDS, Random() % Lexicon_Answers(PLACE_WORDS), answer);
	Board_Reset();

	for (u8 row = 0; row < MAX_GUESSES && !won; ++row)
	{
		DrawCount(GLYPH_DIGIT_0 + 1 + row, COLOUR_WHITE);
		if (!ReadGuess(row, guess))
			return FALSE;
		Video_HideCursor();
		won = Rules_Score(guess, answer, marks);
		Board_Reveal(row, guess, marks);
		Rules_MarkKeys(keys, guess, marks);
		if (won)
		{
			DrawCount(GLYPH_DIGIT_0 + 1 + row, COLOUR_LGREEN);
			Board_Outline(row);
		}
		else
			Board_MarkKeys(guess, keys);
	}

	Rules_Record(&s_Stats, won);
	if (won)
		ShowWin();
	else
	{
		DrawCount(LETTER_X, COLOUR_LRED);
		ShowLoss(answer);
	}

	u8 control;
	do
		control = Controls_Read();
	while (control != CONTROL_ENTER && control != CONTROL_ESCAPE);
	return control == CONTROL_ENTER;
}

void Screens_Game(void)
{
	Video_Show(FALSE);
	LoadVideo("GAME    PAT", VIDEO_PATTERNS);
	Board_Initialize(PLACE_DAY); // the patterns are still in the buffer
	LoadVideo("GAME    COL", VIDEO_COLOURS);
	LoadRam("GAME    DAY", PLACE_DAY, VIDEO_SCREEN_SIZE);
	Video_Text(8, 5, g_Text[LANGUAGE][TEXT_CODE], COLOUR_WHITE);
	Video_Show(TRUE);
	while (PlayRound())
		;
}
