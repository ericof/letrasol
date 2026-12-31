#include "screens.h"
#include "board.h"
#include "disk.h"
#include "stick.h"
#include "lexicon.h"
#include "logo.h"
#include "places.h"
#include "scene.h"
#include "scores.h"
#include "sound.h"
#include "stop.h"
#include "video.h"
#include "../gen/text.h"
#include "../gen/tables.h"
#include "../../src/controls.h"
#include "../../src/rules.h"

// RAM is not clean at power-on: every static variable is set in
// Screens_Initialize, even to zero.
static u16 s_Random;
static u8 s_Credit; // the line at the bottom of the title
static u8 s_Focus; // the language chosen on the title, kept for the next time
static bool s_Told; // that the scores cannot be saved
static u8 s_Words; // the language of the words in memory, or NO_WORDS
#define NO_WORDS 0xFF

// After each use of the disk. Does not return if something is wrong.
static void Stop(const c8* name, u8 result)
{
	Controls_CatchUp();
	if (result != DISK_OK)
		Stop_File(name, result);
}

void Screens_Initialize(void)
{
	s_Random = g_JIFFY;
	s_Credit = (u8)g_JIFFY % CREDIT_COUNT; // how long the disk took to start
	s_Focus = LANG_EN;
	s_Words = NO_WORDS;
	s_Told = FALSE;
	Stop("MUSIC   DAT", Disk_LoadRam("MUSIC   DAT", (u8*)MUSIC_ADDRESS, MUSIC_SIZE));
	Scores_Load();
}

static void LoadVideo(const c8* name, u16 to)
{
	Stop(name, Disk_LoadVideo(name, to, VIDEO_SCREEN_SIZE));
}

// The keyboard, or else a joystick.
static u8 Read(void)
{
	u8 control = Controls_Read();
	return (control == CONTROL_NONE) ? Stick_Read() : control;
}

static u8 CentredX(const u8* text, u8 glyph_width)
{
	return 128 - (Video_TextLength(text) * glyph_width) / 2;
}

//-----------------------------------------------------------------------------
// Title
//-----------------------------------------------------------------------------

// The menu's lines are in the picture. The one chosen is black on white.
#define MENU_COLUMN  9
#define MENU_COLUMNS 14
#define MENU_LINES   14
#define MENU_Y(line) ((u8)(107 + (line) * 16))
#define ON_WHITE     (COLOUR_BLACK << 4 | COLOUR_WHITE)

static void DrawMenuLine(u8 language, bool chosen)
{
	u8 y = MENU_Y(language);
	u8 number[2] = { GLYPH_DIGIT_0 + 1 + language, GLYPH_END };
	Video_Fill(VIDEO_PATTERNS, MENU_COLUMN, y, MENU_COLUMNS, MENU_LINES, 0);
	Video_Fill(VIDEO_COLOURS, MENU_COLUMN, y, MENU_COLUMNS, MENU_LINES, chosen ? ON_WHITE : ONLY(COLOUR_BLACK));
	Video_TextOn(80, y + 4, number, chosen ? ON_WHITE : ON_BLACK(COLOUR_DYELLOW));
	Video_TextOn(98, y + 4, g_Text[language][TEXT_NAME], chosen ? ON_WHITE : ON_BLACK(COLOUR_WHITE));
}

// While the words load: small tiles, in place of the line at the bottom.
#define BAND_COLUMN     6
#define BAND_COLUMNS    20
#define PROGRESS_COLUMN 11
#define PROGRESS_STEPS  5

static void DrawLine(const u8* line)
{
	Video_Fill(VIDEO_PATTERNS, BAND_COLUMN, (u8)(CREDIT_Y - 3), BAND_COLUMNS, SMALL_ROWS, 0);
	Video_Text(CentredX(line, SMALL_W), (u8)CREDIT_Y, line, COLOUR_GREY);
}

static void DrawProgress(u8 step, u8 colour)
{
	Video_Fill(VIDEO_COLOURS, PROGRESS_COLUMN + step * 2, (u8)CREDIT_Y, 1, 8, ON_BLACK(colour));
}

static void StartProgress(void)
{
	Video_Fill(VIDEO_PATTERNS, BAND_COLUMN, (u8)(CREDIT_Y - 3), BAND_COLUMNS, SMALL_ROWS, 0);
	for (u8 i = 0; i < PROGRESS_STEPS; ++i)
	{
		DrawProgress(i, COLOUR_GREY);
		Video_Fill(VIDEO_PATTERNS, PROGRESS_COLUMN + i * 2, (u8)CREDIT_Y, 1, 8, 0x7E);
	}
}

static const c8* const s_WordFiles[] = { "WORDS   EN ", "WORDS   PT ", "WORDS   ES " };

static void LoadWords(u8 language)
{
	u8 step = 0;
	Sound_Mute();
	StartProgress();
	DrawProgress(step++, COLOUR_GREEN);
	if (s_Words != language)
	{
		const c8* name = s_WordFiles[language];
		s_Words = NO_WORDS;
		u16 left;
		Stop(name, Disk_Open(name, WORDS_ROOM, &left));
		u8* to = PLACE_WORDS;
		while (left)
		{
			u16 count = (left < BUFFER_ROOM) ? left : BUFFER_ROOM;
			Stop(name, Disk_Read(to, count));
			to += count;
			left -= count;
			DrawProgress(step++, COLOUR_GREEN); // at most 4 times
		}
		s_Words = language;
	}
	while (step < PROGRESS_STEPS)
		DrawProgress(step++, COLOUR_GREEN);
}

u8 Screens_Title(void)
{
	if (++s_Credit == CREDIT_COUNT)
		s_Credit = 0;
	Sound_Mute();
	Video_Show(FALSE);
	Video_HideSprites();
	LoadVideo("TITLE   PAT", VIDEO_PATTERNS);
	Logo_Initialize(PLACE_BUFFER); // the patterns are still there
	LoadVideo("TITLE   COL", VIDEO_COLOURS);
	DrawLine(g_Credits[s_Credit]);
	DrawMenuLine(s_Focus, TRUE);
	Video_Show(TRUE);
	bool saved = Scores_Save();
	Controls_CatchUp();
	if (!saved && !s_Told) // once is enough: the game goes on without
	{
		s_Told = TRUE;
		DrawLine(g_Unsaved[s_Focus]);
	}
	Sound_Unmute();

	for (bool done = FALSE; !done;)
	{
		u8 control = Read(), previous = s_Focus;
		++s_Random; // how long the player takes is our source of chance
		switch (control)
		{
		case CONTROL_UP:      s_Focus = (s_Focus == 0) ? LANG_COUNT - 1 : s_Focus - 1; break;
		case CONTROL_DOWN:    s_Focus = (s_Focus == LANG_COUNT - 1) ? 0 : s_Focus + 1; break;
		case CONTROL_DIGIT_1:
		case CONTROL_DIGIT_2:
		case CONTROL_DIGIT_3: s_Focus = control - CONTROL_DIGIT_1; done = TRUE; break;
		case CONTROL_ENTER:
		case CONTROL_PRESS:   done = TRUE; break;
		}
		if (s_Focus != previous)
		{
			DrawMenuLine(previous, FALSE);
			DrawMenuLine(s_Focus, TRUE);
			Sound_Play(SFX_KEY);
		}
		Logo_Update();
	}
	LoadWords(s_Focus);
	return s_Focus;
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
static bool ReadGuess(u8 language, u8 row, u8* guess)
{
	u8 length = 0;
	bool message = FALSE;

	Board_ShowCursor(row, 0);
	for (;;)
	{
		u8 control = Read();
		++s_Random;
		Scene_Update();
		if (control == CONTROL_NONE)
			continue;
		if (control >= CONTROL_UP && control <= CONTROL_RIGHT)
		{
			Board_MoveKey(control);
			continue;
		}
		if (control == CONTROL_PRESS)
			control = Board_Key();
		else if (CONTROL_IS_LETTER(control)) // typed on the real keyboard
			Board_HideKey();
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
			Sound_Play(SFX_KEY);
			--length;
			Board_DrawCell(row, length, 0, TILE_EMPTY);
			Board_ShowCursor(row, length);
		}
		else if (CONTROL_IS_LETTER(control) && length < WORD_LENGTH)
		{
			Sound_Play(SFX_KEY);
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
			Sound_Play(SFX_ERROR);
			Board_ShowMessage(row, g_Text[language][problem]);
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
static void DrawAgain(u8 language, u8 y)
{
	const u8* again = g_Text[language][TEXT_AGAIN];
	Video_Text(CentredX(again, SMALL_W), y, again, COLOUR_WHITE);
}

static void ShowWin(u8 language)
{
	const u8* const* texts = g_Text[language];
	const Stats* stats = Scores_Get(language);
	u8 line[40];
	u8* end = AppendText(line, texts[TEXT_WINS]);
	*end++ = GLYPH_SPACE;
	end = AppendNumber(end, stats->wins);
	*end++ = GLYPH_SPACE;
	*end++ = GLYPH_SPACE;
	*end++ = GLYPH_SPACE;
	end = AppendText(end, texts[TEXT_STREAK]);
	*end++ = GLYPH_SPACE;
	end = AppendNumber(end, stats->streak);
	*end = GLYPH_END;

	Sound_Play(SFX_WIN);
	Board_ShowPanel(26, COLOUR_GREEN);
	DrawAgain(language, 183);
	Video_BigText(CentredX(texts[TEXT_WON], BIG_W) + 1, 155, texts[TEXT_WON], s_Sunny);
	Video_Text(CentredX(line, SMALL_W), 174, line, COLOUR_DYELLOW);
	Scene_StartConfetti();
}

static void ShowLoss(u8 language, const u8* answer)
{
	const u8* const* texts = g_Text[language];
	Sound_Play(SFX_LOSE);
	Board_ShowPanel(27, COLOUR_GREY);
	DrawAgain(language, 182);
	Video_BigText(33, 156, texts[TEXT_LOST], s_Moonlit);
	Video_Text(32, 173, texts[TEXT_ANSWER], COLOUR_GREY);
	Board_ShowAnswer(answer);
	Scene_Night();
}

// Plays one round. Returns FALSE if the player wants to leave.
static bool PlayRound(u8 language)
{
	u8 answer[WORD_LENGTH], guess[WORD_LENGTH], marks[WORD_LENGTH];
	u8 keys[LETTER_COUNT];
	bool won = FALSE;
	u8 guesses = 0;

	for (u8 i = 0; i < LETTER_COUNT; ++i)
		keys[i] = MARK_NONE;
	Lexicon_GetAnswer(PLACE_WORDS, Random() % Lexicon_Answers(PLACE_WORDS), answer);
	Board_Reset();

	for (u8 row = 0; row < MAX_GUESSES && !won; ++row)
	{
		DrawCount(GLYPH_DIGIT_0 + 1 + row, COLOUR_WHITE);
		if (!ReadGuess(language, row, guess))
			return FALSE;
		Video_HideCursor();
		++guesses;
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

	Scores_Record(language, won, guesses);
	Board_HideKey();
	if (won)
		ShowWin(language);
	else
	{
		DrawCount(LETTER_X, COLOUR_LRED);
		ShowLoss(language, answer);
	}

	u8 control;
	do
	{
		control = Read();
		Scene_Update();
	}
	while (control != CONTROL_ENTER && control != CONTROL_PRESS && control != CONTROL_ESCAPE);
	Scene_StopConfetti();
	if (control == CONTROL_ESCAPE)
		return FALSE;
	Scene_Day();
	return TRUE;
}

void Screens_Game(u8 language)
{
	Video_Show(FALSE);
	LoadVideo("GAME    PAT", VIDEO_PATTERNS);
	Board_Initialize(language, PLACE_BUFFER); // the patterns are still there
	LoadVideo("GAME    COL", VIDEO_COLOURS);
	Stop("GAME    DAY", Disk_LoadRam("GAME    DAY", PLACE_DAY, VIDEO_SCREEN_SIZE));
	Stop("NIGHT   TAB", Disk_LoadRam("NIGHT   TAB", PLACE_NIGHT, NIGHT_ROOM));
	Scene_Initialize();
	Board_Reset();
	Video_Text(8, 5, g_Text[language][TEXT_CODE], COLOUR_WHITE);
	Video_Show(TRUE);
	Sound_Unmute();
	while (PlayRound(language))
		;
}
