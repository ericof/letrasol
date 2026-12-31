#include "screens.h"
#include "board.h"
#include "controls.h"
#include "lexicon.h"
#include "logo.h"
#include "music.h"
#include "rules.h"
#include "sound.h"
#include "video.h"
#include "../gen/atlas.h"
#include "../gen/layout.h"
#include "../gen/text.h"

#define SEGMENT_LINES 64 // a segment is 8192 bytes, a line is 128

#define MENU_X 70
#define MENU_Y 106
#define PANEL_X 28
#define PANEL_Y 160
#define PANEL_W 200
#define PANEL_H 48
#define LINE(y) ((u8)(PANEL_Y + (y))) // a line inside the panel

// An MSX does not start with clean RAM, and MSXgl does not clear it either: every
// static variable must be set in Screens_Initialize, even to zero.
static bool s_Loaded; // the atlas and the background are in video memory
static Stats s_Stats; // kept while the machine is on; see docs/roadmap.md, step 5
static u16 s_Random;
static u8 s_Credit; // the line at the bottom of the title

// The clock chip that every MSX2 has: a register is chosen, then read or written.
__sfr __at(0xB4) s_ClockRegister;
__sfr __at(0xB5) s_ClockData;
#define CLOCK_SECONDS 0
#define CLOCK_MODE    13
#define CLOCK_BLOCK   0x03 // of the mode: block 0 is the time

// The units of the seconds, 0 to 9: the only thing that differs from one
// power-on to the next. The clock keeps its mode, and so keeps running.
static u8 ClockSeconds(void)
{
	s_ClockRegister = CLOCK_MODE;
	u8 mode = s_ClockData & 0x0F;
	s_ClockData = mode & ~CLOCK_BLOCK;
	s_ClockRegister = CLOCK_SECONDS;
	u8 seconds = s_ClockData & 0x0F;
	s_ClockRegister = CLOCK_MODE;
	s_ClockData = mode;
	return seconds;
}

void Screens_Initialize(void)
{
	s_Loaded = FALSE;
	s_Random = g_JIFFY;
	s_Credit = ClockSeconds() % CREDIT_COUNT;
	s_Stats.played = s_Stats.wins = 0;
	s_Stats.streak = s_Stats.best = 0;
}

//-----------------------------------------------------------------------------
// Title
//-----------------------------------------------------------------------------

static void DrawMenuLine(u8 language, bool selected)
{
	u8 y = MENU_Y + 4 + language * 16;
	u8 number[2] = { GLYPH_DIGIT_0 + 1 + language, GLYPH_END };
	Video_Fill(MENU_X + 4, y, 108, 16, selected ? COLOUR_WHITE : COLOUR_PANEL);
	Video_Text(MENU_X + 14, y + 5, number, selected ? INK_DARK : INK_YELLOW);
	Video_Text(MENU_X + 32, y + 5, g_Text[language][TEXT_NAME], selected ? INK_DARK : INK_WHITE);
}

// Loading, the first time only: five small tiles over the buttons.
static void DrawProgress(u8 step)
{
	Video_Fill(99 + step * 12, 173, 8, 8, COLOUR_GREEN);
}

// The cursor is on a language, or on one of the buttons under them.
enum { FOCUS_MUSIC = LANG_COUNT, FOCUS_ABOUT };

static void DrawButton(u8 focus, bool selected)
{
	u8 button = focus - FOCUS_MUSIC;
	u8 x = button ? BUTTON_ABOUT_X : BUTTON_MUSIC_X;
	u8 y = (u8)(BUTTON_Y + 4);
	Video_Fill(x + 1, (u8)(BUTTON_Y + 1), BUTTON_W - 2, BUTTON_H - 2, selected ? COLOUR_WHITE : COLOUR_PANEL);
	x = Video_Text(x + 4, y, g_ButtonKey[button], selected ? INK_DARK : INK_YELLOW);
	Video_Text(x + ATLAS_SMALL_W, y, g_ButtonLabel[button], selected ? INK_DARK : INK_WHITE);
	if (focus == FOCUS_MUSIC)
	{
		bool on = Music_IsOn();
		Video_Text(MUSIC_STATE_X, y, on ? g_MusicOn : g_MusicOff, selected ? INK_DARK : on ? INK_WHITE : INK_GREY);
	}
}

static void DrawFocus(u8 focus, bool selected)
{
	if (focus < LANG_COUNT)
		DrawMenuLine(focus, selected);
	else
		DrawButton(focus, selected);
}

#define ABOUT_X 14
#define ABOUT_Y 16
#define ABOUT_PITCH 11

// The About page, over the title, until a key is pressed.
static void ShowAbout(void)
{
	Video_Box(8, 8, 240, 196, COLOUR_PANEL, COLOUR_GREY);
	for (u8 i = 0; i < ABOUT_LINES; ++i)
	{
		u8 x = ABOUT_X, y = ABOUT_Y + i * ABOUT_PITCH;
		if (g_AboutSquare[i])
		{
			Video_Fill(x, y, 7, 7, g_AboutSquare[i]);
			x += 3 * ATLAS_SMALL_W;
		}
		Video_Text(x, y, g_About[i], g_AboutInk[i]);
	}
	while (Controls_Read() == CONTROL_NONE) // F1 still works, but stays here
		;
	Sound_Play(SFX_KEY);
}

static void LoadPicture(u8 segment, u8 page, u8 lines, u8* progress)
{
	u8 y = 0;
	while (lines) // counting down, because y would wrap from 192 to 0
	{
		u8 count = (lines < SEGMENT_LINES) ? lines : SEGMENT_LINES;
		Video_LoadLines(segment++, page, y, count);
		y += count;
		lines -= count;
		if (progress && *progress < 5)
			DrawProgress((*progress)++);
	}
}

// Lines 128 to 191 of the title picture, where the buttons are.
#define SEG_TITLE_BUTTONS (SEG_TITLE + 2)

static u8 CentredX(const u8* text, u8 glyph_width)
{
	return 128 - (Video_TextLength(text) * glyph_width) / 2;
}

static void DrawCredit(void)
{
	const u8* line = g_Credits[s_Credit];
	u8 x = CentredX(line, ATLAS_SMALL_W);
	Video_Text(x, (u8)(CREDIT_Y + 1), line, INK_DARK);
	Video_Text(x, (u8)CREDIT_Y, line, INK_WHITE);
}

u8 Screens_Title(void)
{
	u8 focus = LANG_EN;

	if (++s_Credit == CREDIT_COUNT)
		s_Credit = 0;

	for (;;) // once, and again after each visit to the About page
	{
		VDP_CommandWait();
		VDP_EnableDisplay(FALSE);
		VDP_SetPalette(g_PaletteDay);
		LoadPicture(SEG_TITLE, PAGE_SCREEN, SCREEN_LINES, NULL);
		VDP_EnableDisplay(TRUE);

		if (!s_Loaded)
		{
			u8 progress = 0;
			for (u8 i = 0; i < 5; ++i)
				Video_Box(98 + i * 12, 172, 10, 10, COLOUR_PANEL, COLOUR_GREY);
			LoadPicture(SEG_ATLAS, PAGE_ATLAS, ATLAS_H, &progress);
			LoadPicture(SEG_GAME, PAGE_BACKGROUND, SCREEN_LINES, &progress);
			LoadPicture(SEG_LOGO, PAGE_LOGO, LOGO_LINES, &progress);
			s_Loaded = TRUE;
			// The tiles give way to the buttons under them.
			Video_LoadLines(SEG_TITLE_BUTTONS, PAGE_SCREEN, 128, BUTTON_Y + BUTTON_H - 128);
		}
		DrawCredit();
		bool music = Music_IsOn();
		DrawButton(FOCUS_MUSIC, focus == FOCUS_MUSIC);
		DrawButton(FOCUS_ABOUT, focus == FOCUS_ABOUT);
		if (focus < LANG_COUNT)
			DrawMenuLine(focus, TRUE);

		Logo_Start();
		for (bool about = FALSE; !about;)
		{
			u8 control = Controls_Read(), previous = focus;
			++s_Random; // how long the player takes is our source of chance
			switch (control)
			{
			// Up and Down go round the languages and the row of buttons.
			case CONTROL_UP:      focus = (focus == 0) ? FOCUS_MUSIC : (focus == FOCUS_ABOUT) ? LANG_COUNT - 1 : focus - 1; break;
			case CONTROL_DOWN:    focus = (focus < LANG_COUNT) ? focus + 1 : 0; break;
			case CONTROL_LEFT:    if (focus == FOCUS_ABOUT) focus = FOCUS_MUSIC; break;
			case CONTROL_RIGHT:   if (focus == FOCUS_MUSIC) focus = FOCUS_ABOUT; break;
			case CONTROL_DIGIT_1:
			case CONTROL_DIGIT_2:
			case CONTROL_DIGIT_3: Logo_Stop(); return control - CONTROL_DIGIT_1;
			case CONTROL_ABOUT:   about = TRUE; break;
			case CONTROL_ENTER:
				if (focus < LANG_COUNT)
				{
					Logo_Stop();
					return focus;
				}
				if (focus == FOCUS_ABOUT)
					about = TRUE;
				else
				{
					Sound_Play(SFX_KEY);
					Music_Toggle();
				}
				break;
			}
			if (focus != previous)
			{
				Sound_Play(SFX_KEY);
				DrawFocus(previous, FALSE);
				DrawFocus(focus, TRUE);
			}
			if (music != Music_IsOn())
			{
				music = !music;
				DrawButton(FOCUS_MUSIC, focus == FOCUS_MUSIC);
			}
			Logo_Update();
		}
		Logo_Stop();
		Sound_Play(SFX_KEY);
		ShowAbout();
	}
}

//-----------------------------------------------------------------------------
// Game
//-----------------------------------------------------------------------------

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

static void DrawCount(u8 glyph, u8 fill)
{
	u8 text[4] = { glyph, GLYPH_SLASH, GLYPH_DIGIT_0 + MAX_GUESSES, GLYPH_END };
	Video_Fill(224, 5, 22, 11, fill);
	Video_Text(227, 7, text, INK_WHITE);
}

// Waits for a guess that can be played, drawing what is typed.
// Returns FALSE if the player pressed ESC.
static bool ReadGuess(u8 language, u8 row, u8* guess)
{
	u8 length = 0;
	bool message = FALSE;

	for (;;)
	{
		u8 control = Controls_Read();
		++s_Random;
		if (control == CONTROL_NONE)
			continue;
		if (message) // it covers the row: put the letters back
		{
			Board_DrawTyped(row, guess, length);
			message = FALSE;
		}

		if (control == CONTROL_ESCAPE)
			return FALSE;
		if (control == CONTROL_DELETE && length > 0)
		{
			Sound_Play(SFX_KEY);
			--length;
			Board_DrawCell(row, length, 0, TILE_EMPTY);
		}
		else if (CONTROL_IS_LETTER(control) && length < WORD_LENGTH)
		{
			Sound_Play(SFX_KEY);
			guess[length] = control;
			Board_DrawCell(row, length, control, TILE_TYPED);
			++length;
		}
		else if (control == CONTROL_ENTER)
		{
			u8 problem = TEXT_COUNT;
			if (length < WORD_LENGTH)
				problem = TEXT_SHORT;
			else if (!Lexicon_Accepts(&g_Lexicons[language], guess))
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

static void ShowWin(u8 language)
{
	const u8* const* texts = g_Text[language];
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

	Sound_Play(SFX_WIN);
	Video_Box(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, COLOUR_PANEL, COLOUR_GREEN);
	Video_BigText(CentredX(texts[TEXT_WON], ATLAS_BIG_W) + 1, LINE(6), texts[TEXT_WON]);
	Video_Text(CentredX(line, ATLAS_SMALL_W), LINE(26), line, INK_YELLOW);
}

static void ShowLoss(u8 language, const u8* answer)
{
	Sound_Play(SFX_LOSE);
	Video_Box(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, COLOUR_PANEL, COLOUR_GREY);
	Video_BigText(PANEL_X + 7, LINE(5), g_Text[language][TEXT_LOST]);
	Video_Text(PANEL_X + 6, LINE(23), g_Text[language][TEXT_ANSWER], INK_WHITE);
	for (u8 i = 0; i < WORD_LENGTH; ++i)
		Board_DrawTile(PANEL_X + 88 + i * 22, LINE(6), answer[i], TILE_CORRECT);
	Video_Fade(g_PaletteDay, g_PaletteNight);
}

// Plays one round. Returns FALSE if the player wants to leave.
static bool PlayRound(u8 language)
{
	const Lexicon* lexicon = &g_Lexicons[language];
	u8 answer[WORD_LENGTH], guess[WORD_LENGTH], marks[WORD_LENGTH];
	u8 keys[LETTER_COUNT];
	bool won = FALSE;

	for (u8 i = 0; i < LETTER_COUNT; ++i)
		keys[i] = MARK_NONE;
	Lexicon_GetAnswer(lexicon, Random() % lexicon->answers, answer);

	Video_Restore(0, 0, 256, SCREEN_LINES);
	Video_Text(13, 7, g_Text[language][TEXT_CODE], INK_WHITE);
	Board_DrawEmpty();
	Board_DrawKeys(language, keys);

	for (u8 row = 0; row < MAX_GUESSES && !won; ++row)
	{
		DrawCount(GLYPH_DIGIT_0 + 1 + row, COLOUR_PANEL);
		if (!ReadGuess(language, row, guess))
			return FALSE;
		won = Rules_Score(guess, answer, marks);
		Board_Reveal(row, guess, marks);
		Rules_MarkKeys(keys, guess, marks);
		if (won)
		{
			DrawCount(GLYPH_DIGIT_0 + 1 + row, COLOUR_GREEN);
			Board_Outline(row);
		}
		else
			Board_DrawKeys(language, keys);
	}

	Rules_Record(&s_Stats, won);
	if (won)
		ShowWin(language);
	else
	{
		DrawCount(LETTER_X, COLOUR_PANEL);
		ShowLoss(language, answer);
	}
	const u8* again = g_Text[language][TEXT_AGAIN];
	Video_Text(CentredX(again, ATLAS_SMALL_W), LINE(37), again, INK_WHITE);

	u8 control;
	do
		control = Controls_Read();
	while (control != CONTROL_ENTER && control != CONTROL_ESCAPE);

	if (!won)
		Video_Fade(g_PaletteNight, g_PaletteDay);
	return control == CONTROL_ENTER;
}

void Screens_Game(u8 language)
{
	while (PlayRound(language))
		;
}
