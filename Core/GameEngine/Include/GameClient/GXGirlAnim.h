// GeneralsX: the faction girl moves. With GXGirl.ini "Motion = On" every face is a small loop of two pictures, the
// one she always had and a second frame beside it in the Textures folder ("GXGirl_usa_happy_b.tga"), and her panel
// moves her a little with it:
//
//   calm      she blinks now and then (frame B: eyes closed), and breathes
//   happy     a cheer: frame B at the top of a little hop
//   worried   she glances aside for a moment, and sways
//   panic     a fast flail, and she shakes
//   angry     she scolds: frame B with her mouth open, a stomp with each word
//   explain   she talks: her mouth opens and closes, and she nods
//
// A face without a second picture keeps its one picture and only moves. Without the line: the still girl as before.
// Nothing of the engine is included here: the rules are tested alone (tests/gx/girl_anim_test.cpp).

#pragma once

#include <math.h>

#include "GameClient/GXGirl.h"		// the faces

namespace GXGirlAnim
{

/// GXGirl.ini "Motion = On" (or Yes, 1). The first line of the key counts.
inline bool motionIn( const char *text )
{
	for (const char *line = text; line != nullptr && *line != 0; )
	{
		if (const char *value = GXStrikeWarn::valueOf( line, "motion" ))
			return !( GXStrikeWarn::sameWord( value, "off" ) || GXStrikeWarn::sameWord( value, "no" ) || *value == '0' );
		while (*line != 0 && *line != '\n')
			++line;
		if (*line == '\n')
			++line;
	}
	return true;		// she moves unless the file says "Motion = Off" (the user's pick, 2027-01-02)
}

/// "GXGirl_usa_happy_b.tga": a face's second frame. `out` holds 32 characters.
inline void fileNameB( GXGirl::Girl girl, GXGirl::Face face, char *out )
{
	out[0] = 0;
	if (girl == GXGirl::G_NONE)
		return;
	GXGirl::append( out, 32, "GXGirl_" );
	GXGirl::append( out, 32, GXGirl::girlName( girl ) );
	GXGirl::append( out, 32, "_" );
	GXGirl::append( out, 32, GXGirl::faceName( face ) );
	GXGirl::append( out, 32, "_b.tga" );
}

// ---- which of the two pictures ---------------------------------------------------------------------------------------

enum Frame { FR_A, FR_B };

enum
{
	BLINK_EVERY_MS = 4200,		///< one blink in each stretch of this length, at another moment each time
	BLINK_MS = 130,
	BLINK_AGAIN_MS = 270,			///< a second blink starts this long after the first, one stretch in four
	CHEER_MS = 640,
	GLANCE_EVERY_MS = 2600,
	GLANCE_FROM_MS = 1500,
	GLANCE_MS = 900,
	FLAIL_MS = 280,
	SCOLD_MS = 520,
	TALK_STEP_MS = 110
};

/// A number that looks thrown, from a count: which moment she blinks at must not repeat like a clock.
inline unsigned mix( unsigned n )
{
	n ^= n >> 16;
	n *= 0x7feb352dU;
	n ^= n >> 15;
	n *= 0x846ca68bU;
	n ^= n >> 16;
	return n;
}

/// The picture of `face` at `ms` (wall clock). `salt` differs per match, so two matches do not blink alike.
inline Frame frameFor( int face, unsigned ms, unsigned salt )
{
	switch (face)
	{
		case GXGirl::F_CALM:
		{
			const unsigned turn = ms / (unsigned)BLINK_EVERY_MS, at = ms % (unsigned)BLINK_EVERY_MS;
			const unsigned dice = mix( turn ^ salt );
			const unsigned start = 400 + dice % (unsigned)( BLINK_EVERY_MS - 400 - BLINK_AGAIN_MS - BLINK_MS - 100 );
			if (at >= start && at < start + BLINK_MS)
				return FR_B;
			if (((dice >> 12) & 3) == 0 && at >= start + BLINK_AGAIN_MS && at < start + BLINK_AGAIN_MS + BLINK_MS)
				return FR_B;
			return FR_A;
		}
		case GXGirl::F_HAPPY:
			return ms % (unsigned)CHEER_MS >= (unsigned)CHEER_MS / 2 ? FR_B : FR_A;
		case GXGirl::F_WORRIED:
		{
			const unsigned at = ms % (unsigned)GLANCE_EVERY_MS;
			return at >= (unsigned)GLANCE_FROM_MS && at < (unsigned)( GLANCE_FROM_MS + GLANCE_MS ) ? FR_B : FR_A;
		}
		case GXGirl::F_PANIC:
			return ms % (unsigned)FLAIL_MS >= (unsigned)FLAIL_MS / 2 ? FR_B : FR_A;
		case GXGirl::F_ANGRY:
			return ms % (unsigned)SCOLD_MS >= (unsigned)SCOLD_MS / 2 ? FR_B : FR_A;
		case GXGirl::F_EXPLAIN:
		{
			// talking: open, open, shut, open, shut, shut, open, shut ... never a steady beat
			static const char shut[8] = { 0, 0, 1, 0, 1, 1, 0, 1 };
			return shut[(ms / (unsigned)TALK_STEP_MS) % 8] ? FR_B : FR_A;
		}
		default:
			return FR_A;
	}
}

// ---- how she moves in her panel --------------------------------------------------------------------------------------

/// Pixels: to the right, up off the ground, and taller (her feet stay where they are; less than 0 = she ducks).
struct Move
{
	int dx, lift, grow;
};

inline int whole( double v ) { return (int)( v < 0.0 ? v - 0.5 : v + 0.5 ); }

inline double wave( unsigned ms, unsigned every ) { return sin( (double)( ms % every ) / (double)every * 6.283185307179586 ); }

/// Her move at `ms` for a face; `unit` is one pixel of the HUD's scale (S(1)), at least 1. lift + grow never pass
/// `reach`, the room kept free over her head, and she never ducks or steps aside more than `reach` either.
inline Move moveFor( int face, unsigned ms, int unit, int reach )
{
	Move m = { 0, 0, 0 };
	if (unit < 1)
		unit = 1;
	const double u = (double)unit;
	switch (face)
	{
		case GXGirl::F_HAPPY:
		{
			// up while frame B shows, down for frame A
			const double hop = wave( ms + (unsigned)CHEER_MS / 2, (unsigned)CHEER_MS );
			m.lift = whole( (hop > 0.0 ? hop : 0.0) * 3.0 * u );
			break;
		}
		case GXGirl::F_WORRIED:
			m.dx = whole( wave( ms, 1800 ) * 1.5 * u );
			m.grow = whole( wave( ms, 1600 ) * 1.0 * u );
			break;
		case GXGirl::F_PANIC:
			m.dx = (ms / 70) % 2 == 0 ? -unit * 2 : unit * 2;
			m.grow = (ms / 140) % 2 == 0 ? 0 : unit;
			break;
		case GXGirl::F_ANGRY:
		{
			// a stomp when her mouth opens: she ducks for a moment and shakes
			const unsigned at = (ms + (unsigned)SCOLD_MS / 2) % (unsigned)SCOLD_MS;
			if (at < 90)
				m.grow = -unit * 2;
			if (at < 180)
				m.dx = (at / 45) % 2 == 0 ? unit : -unit;
			break;
		}
		case GXGirl::F_EXPLAIN:
			m.grow = whole( wave( ms, 880 ) * 1.5 * u );
			break;
		default:
			m.grow = whole( wave( ms, 3200 ) * 2.0 * u );		// calm: a slow breath
			break;
	}
	if (reach < 0)
		reach = 0;
	if (m.dx > reach) m.dx = reach;
	if (m.dx < -reach) m.dx = -reach;
	if (m.grow < -reach) m.grow = -reach;
	if (m.grow > reach) m.grow = reach;
	if (m.lift < 0) m.lift = 0;
	if (m.lift + m.grow > reach)
		m.lift = reach - m.grow;
	return m;
}

enum { JUMP_MS = 300 };

/// A click on her: how high she jumps `since` ms after it, `high` at the top; 0 when it is over.
inline int jumpFor( unsigned since, int high )
{
	if (since >= (unsigned)JUMP_MS || high <= 0)
		return 0;
	return whole( sin( (double)since / (double)JUMP_MS * 3.141592653589793 ) * (double)high );
}

}	// namespace GXGirlAnim
