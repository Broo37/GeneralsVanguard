// GeneralsX: the faction girl's own panel. With GXGirl.ini "Panel = Body" or "Panel = Both" she is on the HUD for the
// whole match, in the free corner beside the command bar (GXGirlPlace.h: the right one, or the left with
// "Place = Left"): her whole body with a slow breath, the last things she said beside her, her mood on top.
// "Both" shows a close-up of her face and her words in a strip over the panel while she talks; "Body" keeps the
// whole body and lights the new line in the list. Her notes at the top right and the whole girl above the bar are
// not drawn then: all she says is said here. A click on her gets an answer, a second click repeats what she said
// last, and she minds being poked. Without the line: "Both". "Panel = Off", or where no corner is free: no panel,
// everything as before.
// Nothing of the engine is included here: the rules are tested alone (tests/gx/girl_panel_test.cpp).

#pragma once

#include <math.h>
#include <string.h>

#include "GameClient/GXStrikeWarn.h"		// valueOf and sameWord: GXGirl.ini is read the same way

namespace GXGirlPanel
{

enum Panel { PN_OFF, PN_BODY, PN_BOTH };

inline Panel panelIn( const char *text )
{
	for (const char *line = text; line != nullptr && *line != 0; )
	{
		if (const char *value = GXStrikeWarn::valueOf( line, "panel" ))
		{
			// the first line of the key counts; a word that is none of the three is the usual, as no line is
			if (GXStrikeWarn::sameWord( value, "off" ) || GXStrikeWarn::sameWord( value, "no" ) || *value == '0')
				return PN_OFF;
			if (GXStrikeWarn::sameWord( value, "body" ) || *value == '1')
				return PN_BODY;
			return PN_BOTH;
		}
		while (*line != 0 && *line != '\n')
			++line;
		if (*line == '\n')
			++line;
	}
	return PN_BOTH;		// her own panel is the usual (the user's pick, 2027-01-02); "Panel = Off" is the girl as before
}

// ---- what she said: the newest first ---------------------------------------------------------------------------------

enum { LOG_MAX = 4, LOG_CHARS = 120 };

struct Entry
{
	int moment;
	int count;				///< "3 BUILDINGS READY"
	unsigned from;		///< the frame her card came up: with the moment, which card it is
	char line[LOG_CHARS];
};

struct Log
{
	Entry entry[LOG_MAX];
	int count;
};

inline void logReset( Log &log ) { log.count = 0; }

/// A card she showed. The same card told again (a building that joins "2 BUILDINGS READY") only changes its count.
inline void logAdd( Log &log, int moment, int count, unsigned from, const char *line )
{
	for (int i = 0; i < log.count; ++i)
		if (log.entry[i].moment == moment && log.entry[i].from == from)
		{
			log.entry[i].count = count;
			return;
		}
	if (log.count < LOG_MAX)
		++log.count;
	for (int i = log.count - 1; i > 0; --i)
		log.entry[i] = log.entry[i - 1];
	Entry &e = log.entry[0];
	e.moment = moment;
	e.count = count;
	e.from = from;
	int n = 0;
	for (; line != nullptr && line[n] != 0 && n < LOG_CHARS - 1; ++n)
		e.line[n] = line[n];
	e.line[n] = 0;
}

/// A card's count as it stands now (a reminder's count is set after the card came up).
inline void logCount( Log &log, int moment, unsigned from, int count )
{
	for (int i = 0; i < log.count; ++i)
		if (log.entry[i].moment == moment && log.entry[i].from == from)
			log.entry[i].count = count;
}

// ---- a click on her ---------------------------------------------------------------------------------------------------

enum { POKE_AGAIN_MS = 2500, POKE_ANNOYED_AT = 4, POKE_SHOW_MS = 3500 };
enum { POKE_FIRST = 1, POKE_AGAIN = 2, POKE_ANNOYED = 3 };

struct Poke
{
	unsigned lastMs;
	int count;		///< clicks in a row, each within POKE_AGAIN_MS of the one before
};

inline void pokeReset( Poke &poke ) { poke.lastMs = 0; poke.count = 0; }

/// A click at nowMs (wall clock, wraps like timeGetTime): how she takes it.
inline int pokeTick( Poke &poke, unsigned nowMs )
{
	poke.count = poke.count > 0 && nowMs - poke.lastMs < (unsigned)POKE_AGAIN_MS ? poke.count + 1 : 1;
	poke.lastMs = nowMs;
	if (poke.count >= POKE_ANNOYED_AT)
		return POKE_ANNOYED;
	return poke.count == 1 ? POKE_FIRST : POKE_AGAIN;
}

/// What she answers. girl: 0 USA, 1 China, 2 GLA (GXGirl::Girl); anything else speaks as the USA girl.
inline const char *pokeLine( int girl, int level, unsigned salt )
{
	static const char *const lines[3][3][2] = {
		{ { "Yes, Commander?", "Standing by, Commander." },
			{ "Still here, Commander!", "You called?" },
			{ "Commander! I am working here!", "Stop poking me, Commander!" } },
		{ { "Yes, General?", "Awaiting orders, General." },
			{ "I am listening, General.", "At your side, General." },
			{ "General, the factory does not run itself!", "One more and I file a complaint, General." } },
		{ { "Yes, Boss?", "What do you need, Boss?" },
			{ "Still here, Boss.", "I heard you the first time." },
			{ "Boss! My hands are full of engine!", "Poke the enemy, Boss, not me!" } } };
	const int g = girl >= 0 && girl < 3 ? girl : 0;
	const int l = level == POKE_ANNOYED ? 2 : level == POKE_AGAIN ? 1 : 0;
	return lines[g][l][salt % 2];
}

inline const char *pokeHeadline( int level ) { return level == POKE_ANNOYED ? "HEY!" : "YES?"; }

// ---- her mood while she is quiet -------------------------------------------------------------------------------------

enum Mood { MOOD_CALM, MOOD_HAPPY, MOOD_ALERT, MOOD_PANIC, MOOD_ANGRY };		// angry: only when she is poked
enum { HAPPY_SECONDS = 8 };

/// strike: an enemy strike is on its way. fighting: her last "under attack" is fresh. goodAgo: seconds since her
/// last good news, negative = none yet.
inline Mood moodFor( bool strike, bool fighting, int goodAgo )
{
	if (strike)
		return MOOD_PANIC;
	if (fighting)
		return MOOD_ALERT;
	return goodAgo >= 0 && goodAgo < HAPPY_SECONDS ? MOOD_HAPPY : MOOD_CALM;
}

inline const char *moodWord( Mood mood )
{
	static const char *const words[5] = { "CALM", "HAPPY", "ALERT", "DANGER", "ANGRY" };
	return words[mood >= 0 && mood < 5 ? mood : 0];
}

// ---- her slow breath ---------------------------------------------------------------------------------------------------

enum { BREATH_MS = 3200 };

/// How many pixels she stands lower at `ms` (wall clock): a sine between -reach and +reach, one breath every 3.2 s.
inline int breath( unsigned ms, int reach )
{
	const double turn = (double)( ms % (unsigned)BREATH_MS ) / (double)BREATH_MS;
	const double y = sin( turn * 6.283185307179586 ) * (double)reach;
	return (int)( y < 0.0 ? y - 0.5 : y + 0.5 );
}

/// The part of her picture her whole body is in, whichever girl and face (the pictures are square, she is not).
inline void bodyBox( float &u0, float &v0, float &u1, float &v1 )
{
	u0 = 0.15f;
	v0 = 0.015f;
	u1 = 0.85f;
	v1 = 0.965f;
}

// ---- where the panel is ------------------------------------------------------------------------------------------------

struct Box
{
	int x, y, w, h;
};

/// The panel in a free corner: the pixels from gapLeft to gapRight are free from topLimit down to the screen's lower
/// edge. `wide` and `tall` are what it wants, `pad` its air. w = 0: the corner is too small for her.
inline Box panelFor( int gapLeft, int gapRight, int topLimit, int screenH, int wide, int tall, int pad )
{
	Box b;
	b.x = b.y = b.w = b.h = 0;
	const int roomW = gapRight - gapLeft - 2 * pad, roomH = screenH - pad - topLimit;
	if (wide <= 0 || tall <= 0 || roomW * 3 < wide * 2 || roomH * 3 < tall * 2)
		return b;
	b.w = roomW < wide ? roomW : wide;
	b.h = roomH < tall ? roomH : tall;
	b.x = gapLeft + pad + (roomW - b.w) / 2;
	b.y = screenH - pad - b.h;
	return b;
}

}	// namespace GXGirlPanel
