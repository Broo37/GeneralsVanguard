/*
**	GeneralsX: mission subtitles. The game's text file carries what every spoken mission line says, under
**	"DIALOGEVENT:<speech name>Subtitle", and the English ones start with '*': the mark that tells the retail game
**	not to show them. With "Subtitles = 1" in <user data>/GXHud.ini the line is shown anyway, at the bottom of the
**	screen, for as long as it takes to read. Screen only: nothing of the match changes.
**
**	This header is pure (no engine types): ci/gxsubtitle_test.cpp compiles it alone.
*/

#pragma once

#include <cstddef>

namespace GXSubtitle
{

enum
{
	SLOTS = 3,						///< lines on the screen at once; a fourth takes the oldest one's place
	SHORTEST_MS = 3000,
	LONGEST_MS = 16000,
	BASE_MS = 1800,
	MS_PER_LETTER = 60,
	FADE_MS = 400
};

/// The line without the '*' mark and the blanks around it. Points into the given text; "" when nothing is left.
inline const wchar_t *spoken( const wchar_t *text )
{
	if (text == nullptr)
		return L"";
	while (*text == L'*' || *text == L' ' || *text == L'\t' || *text == L'\r' || *text == L'\n')
		++text;
	return text;
}

/// Is there anything to read? A line of only marks, blanks or the stage direction "<...>" is not shown.
inline bool worthShowing( const wchar_t *text )
{
	const wchar_t *p = spoken( text );
	if (*p == L'\0')
		return false;
	if (*p == L'<')
	{
		const wchar_t *q = p;
		while (*q != L'\0' && *q != L'>')
			++q;
		if (*q == L'>')
		{
			++q;
			while (*q == L' ' || *q == L'\t' || *q == L'\r' || *q == L'\n')
				++q;
			if (*q == L'\0')
				return false;	// "<Cheering>"
		}
	}
	return true;
}

/// How long a line of that many letters stays, in milliseconds.
inline unsigned int showMs( size_t letters )
{
	if (letters >= (size_t)LONGEST_MS / MS_PER_LETTER)
		return LONGEST_MS;	// also keeps the sum below from running over
	const unsigned int ms = (unsigned int)BASE_MS + (unsigned int)MS_PER_LETTER * (unsigned int)letters;
	if (ms < SHORTEST_MS)
		return SHORTEST_MS;
	if (ms > LONGEST_MS)
		return LONGEST_MS;
	return ms;
}

/// Which slot a new line takes: the first free one, else the oldest. ageMs is how long each has been showing.
inline int slotFor( const bool live[SLOTS], const unsigned int ageMs[SLOTS] )
{
	int oldest = 0;
	for (int i = 0; i < SLOTS; ++i)
	{
		if (!live[i])
			return i;
		if (ageMs[i] > ageMs[oldest])
			oldest = i;
	}
	return oldest;
}

/// 0..255: full while the line shows, falling to nothing over its last FADE_MS.
inline int alphaAt( unsigned int ageMs, unsigned int lifeMs )
{
	if (ageMs >= lifeMs)
		return 0;
	const unsigned int left = lifeMs - ageMs;
	if (left >= FADE_MS)
		return 255;
	return (int)(left * 255u / FADE_MS);
}

}	// namespace GXSubtitle
