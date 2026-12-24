/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// The sums behind the attack-range rings (W3DDevice/GameClient/GXRangeRings.h draws them): how far a thing reaches,
// which rings that makes, how a ring is cut into points and dashes, and the GXRings.ini settings.
// Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <math.h>

namespace GXRingMath
{

enum
{
	MAX_POINTS = 161,				///< points of one ring
	MIN_DASHES = 12,
	MAX_DASHES = 40,
	STEPS_PER_DASH = 4,			///< steps along the ring for one dash and the gap after it
	LIT_STEPS = 2,					///< how many of those steps are the dash
	MAX_KINDS = 64					///< kinds of selected things that get rings when one set per kind is drawn
};

const float MAX_SANE_RANGE = 3000.0f;		///< longer than any map-wide weapon worth a ring
const float DASH_PERIOD = 64.0f;				///< a dash and its gap, along the ring, in world units
const float SAME_REACH = 2.0f;					///< ground and air reach closer than this are one ring
const float NEIGHBOUR_FACTOR = 1.5f;		///< while placing: how far apart two reaches still count as neighbours

/// How far a thing can hit, measured from its middle. 0 = cannot hit that kind of target.
struct Reach
{
	float ground;
	float air;
};

inline bool armed( const Reach &reach )
{
	return reach.ground > 0.0f || reach.air > 0.0f;
}

inline float longest( const Reach &reach )
{
	return reach.ground > reach.air ? reach.ground : reach.air;
}

/// One weapon: its range counts for the kinds of target it can hit, when it is the longest so far.
inline void take( Reach &reach, bool hitsGround, bool hitsAir, float range )
{
	if( range <= 0.0f || range >= MAX_SANE_RANGE )
		return;
	if( hitsGround && range > reach.ground )
		reach.ground = range;
	if( hitsAir && range > reach.air )
		reach.air = range;
}

/// The reach with `by` added to the parts it has: the shooter's own body, or the building it shoots from.
inline Reach grown( const Reach &reach, float by )
{
	Reach out = reach;
	if( by <= 0.0f )
		return out;
	if( out.ground > 0.0f )
		out.ground += by;
	if( out.air > 0.0f )
		out.air += by;
	return out;
}

/// `into` also reaches as far as `other`: soldiers in a bunker, the soldiers of a Stinger Site.
inline void merge( Reach &into, const Reach &other )
{
	if( other.ground > into.ground )
		into.ground = other.ground;
	if( other.air > into.air )
		into.air = other.air;
}

struct RingPair
{
	bool ground;		///< the solid ring
	bool air;				///< the dashed ring
};

/// Ground ring when it can hit the ground; air ring when that reach differs, or when air is all it has.
inline RingPair rings( const Reach &reach )
{
	RingPair pair;
	pair.ground = reach.ground > 0.0f;
	pair.air = reach.air > 0.0f && ( !pair.ground || fabs( reach.air - reach.ground ) > SAME_REACH );
	return pair;
}

/// While placing a building: does a defense `dx, dy` away, reaching `mine`, matter to one reaching `placing`?
inline bool nearEnough( float dx, float dy, float mine, float placing )
{
	const float limit = ( mine + placing ) * NEIGHBOUR_FACTOR;
	return dx * dx + dy * dy <= limit * limit;
}

/// Steps of a solid ring: more when it is bigger, so it still follows the ground.
inline int solidSteps( float radius )
{
	int steps = (int)( radius / 4.0f );
	if( steps < 48 )
		steps = 48;
	if( steps > MAX_POINTS - 1 )
		steps = MAX_POINTS - 1;
	return steps;
}

/// Dashes of a dashed ring: about DASH_PERIOD long each, and a whole number so the ring closes cleanly.
inline int dashCount( float radius )
{
	int count = (int)( 6.2831853f * radius / DASH_PERIOD + 0.5f );
	if( count < MIN_DASHES )
		count = MIN_DASHES;
	if( count > MAX_DASHES )
		count = MAX_DASHES;
	return count;
}

inline int dashedSteps( int dashes )
{
	return dashes * STEPS_PER_DASH;
}

/// Where point `index` of a dashed ring sits in the dash picture, which repeats once per dash.
inline float dashV( int index )
{
	return (float)index / (float)STEPS_PER_DASH;
}

/// Is the dash picture lit at `v`? The first half of every repeat is the dash, the rest the gap.
inline bool dashLit( float v )
{
	return v - floorf( v ) < (float)LIT_STEPS / (float)STEPS_PER_DASH;
}

struct Settings
{
	bool on;								///< rings on selection and while placing (the hold key always works)
	bool dashesInPieces;		///< draw every dash as its own line, the slower way that needs no dash picture
};

inline bool sameWord( const char *text, const char *word )
{
	for( ; *word != 0; ++text, ++word )
	{
		char c = *text;
		if( c >= 'A' && c <= 'Z' )
			c = (char)( c - 'A' + 'a' );
		if( c != *word )
			return false;
	}
	return true;
}

/// The value after "key =" on a line that starts with `key`, or null. `key` in small letters.
inline const char *valueOf( const char *line, const char *key )
{
	const char *p = line;
	while( *p == ' ' || *p == '\t' )
		++p;
	if( !sameWord( p, key ) )
		return nullptr;
	while( *key != 0 )
	{
		++p;
		++key;
	}
	while( *p == ' ' || *p == '\t' )
		++p;
	if( *p != '=' )
		return nullptr;
	++p;
	while( *p == ' ' || *p == '\t' || *p == '"' )
		++p;
	return p;
}

/// The text of GXRings.ini. "Rings = Off" (also No, False, 0) switches the rings off; "Dashes = Pieces" picks the
/// slower dashes. Anything else, or no such line, leaves the usual: on, dashes as one line. The first line of a key
/// counts.
inline Settings settingsIn( const char *text )
{
	Settings settings;
	settings.on = true;
	settings.dashesInPieces = false;
	bool hadRings = false, hadDashes = false;
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		const char *value = hadRings ? nullptr : valueOf( line, "rings" );
		if( value != nullptr )
		{
			hadRings = true;
			settings.on = !( sameWord( value, "off" ) || sameWord( value, "no" ) || sameWord( value, "false" ) || *value == '0' );
		}
		value = hadDashes ? nullptr : valueOf( line, "dashes" );
		if( value != nullptr )
		{
			hadDashes = true;
			settings.dashesInPieces = sameWord( value, "pieces" );
		}
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
	return settings;
}

/// The on/off switch and its key.
struct Toggle
{
	bool on;
	bool wasDown;
};

/// Call every frame with the key's state. Flips the switch once per press; true when it has just flipped.
inline bool press( Toggle &toggle, bool down )
{
	const bool flipped = down && !toggle.wasDown;
	if( flipped )
		toggle.on = !toggle.on;
	toggle.wasDown = down;
	return flipped;
}

/// The kinds of thing that already have rings this frame.
struct Kinds
{
	const void *seen[MAX_KINDS];
	int count;
};

/// True the first time a kind is asked about, while the list has room: only then does it get rings.
inline bool firstOfKind( Kinds &kinds, const void *kind )
{
	for( int i = 0; i < kinds.count; ++i )
		if( kinds.seen[i] == kind )
			return false;
	if( kinds.count >= MAX_KINDS )
		return false;
	kinds.seen[kinds.count++] = kind;
	return true;
}

}	// namespace GXRingMath
