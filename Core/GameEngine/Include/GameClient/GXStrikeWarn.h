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

// The sums behind the strike warnings: which enemy superweapons are about to be ready, where a strike was fired at and
// for how long its ring shows, a readable name for a power, and the GXStrikes.ini settings.
// Nothing of the game is used here, so this header can be built and tested on its own. The game's side is in
// GameClient/GXStrikeGlue.h.

#pragma once

#include <string.h>

namespace GXStrikeWarn
{

enum
{
	MAX_STRIKES = 16,				///< rings on the ground at one time
	MAX_SOON = 8,						///< superweapons listed as "ready soon"
	NAME_CHARS = 40,
	DEFAULT_WARN_SECONDS = 60,
	MIN_WARN_SECONDS = 10,
	MAX_WARN_SECONDS = 300,
	RING_SECONDS = 15				///< how long a strike's ring stays
};

const float DEFAULT_RADIUS = 150.0f;		///< a power that says nothing about its size
const float MIN_RADIUS = 60.0f;
const float MAX_RADIUS = 700.0f;
const float SAME_STRIKE = 40.0f;				///< the same power fired again this close is the same strike

struct Settings
{
	bool on;
	int warnSeconds;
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
	p += strlen( key );
	while( *p == ' ' || *p == '\t' )
		++p;
	if( *p != '=' )
		return nullptr;
	++p;
	while( *p == ' ' || *p == '\t' || *p == '"' )
		++p;
	return p;
}

/// The text of GXStrikes.ini. "Strikes = Off" (also No, False, 0) switches the warnings off; "WarnSeconds = 90" sets
/// how long before a superweapon is ready the warning starts. The first line of a key counts.
inline Settings settingsIn( const char *text )
{
	Settings settings;
	settings.on = true;
	settings.warnSeconds = DEFAULT_WARN_SECONDS;
	bool hadOn = false, hadSeconds = false;
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		const char *value = hadOn ? nullptr : valueOf( line, "strikes" );
		if( value != nullptr )
		{
			hadOn = true;
			settings.on = !( sameWord( value, "off" ) || sameWord( value, "no" ) || sameWord( value, "false" ) || *value == '0' );
		}
		value = hadSeconds ? nullptr : valueOf( line, "warnseconds" );
		if( value != nullptr )
		{
			hadSeconds = true;
			int n = 0, digits = 0;
			for( ; *value >= '0' && *value <= '9' && digits < 6; ++value, ++digits )
				n = n * 10 + ( *value - '0' );
			if( digits > 0 )
				settings.warnSeconds = n < MIN_WARN_SECONDS ? MIN_WARN_SECONDS : n > MAX_WARN_SECONDS ? MAX_WARN_SECONDS : n;
		}
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
	return settings;
}

inline void copyName( char *out, const char *name )
{
	int i = 0;
	for( ; name != nullptr && name[i] != 0 && i < NAME_CHARS - 1; ++i )
		out[i] = name[i];
	out[i] = 0;
}

/// A power's name for the screen, in capitals, from its name in the game's data: "SuperweaponScudStorm" is
/// "SCUD STORM", "Airf_SpecialPowerCarpetBomb" is "CARPET BOMB", "SpecialPowerA10ThunderboltMissileStrike1" is
/// "A10 THUNDERBOLT MISSILE STRIKE". The general's prefix, the kind of power and a trailing level number go; a space
/// goes in where a word starts.
inline void prettyName( const char *templateName, char *out )
{
	out[0] = 0;
	if( templateName == nullptr )
		return;
	const char *p = templateName;
	const char *under = strrchr( p, '_' );
	if( under != nullptr && under[1] != 0 )
		p = under + 1;
	static const char *const kinds[] = { "superweapon", "specialpower", "specialability", "early" };
	for( bool cut = true; cut; )
	{
		cut = false;
		for( int k = 0; k < 4; ++k )
		{
			const size_t n = strlen( kinds[k] );
			if( sameWord( p, kinds[k] ) && p[n] != 0 )
			{
				p += n;
				cut = true;
			}
		}
	}
	size_t len = strlen( p );
	while( len > 1 && p[len - 1] >= '0' && p[len - 1] <= '9' && !( p[len - 2] >= '0' && p[len - 2] <= '9' ) && len > 2
			&& !( p[len - 2] >= 'A' && p[len - 2] <= 'Z' ) )
		--len;		// "Strike1" loses its level; "A10" keeps its number
	int o = 0;
	for( size_t i = 0; i < len && o < NAME_CHARS - 2; ++i )
	{
		const char c = p[i];
		const bool upper = c >= 'A' && c <= 'Z', digit = c >= '0' && c <= '9';
		if( i > 0 )
		{
			const char b = p[i - 1];
			const bool bLower = b >= 'a' && b <= 'z', bUpper = b >= 'A' && b <= 'Z', bDigit = b >= '0' && b <= '9';
			const bool nextLower = i + 1 < len && p[i + 1] >= 'a' && p[i + 1] <= 'z';
			if( ( upper && ( bLower || bDigit || ( bUpper && nextLower ) ) ) || ( digit && bLower ) )
				out[o++] = ' ';
		}
		out[o++] = ( c >= 'a' && c <= 'z' ) ? (char)( c - 'a' + 'A' ) : c;
	}
	out[o] = 0;
}

/// Does a power of this kind do the player no harm? `kind` is the Enum of its SpecialPower block ("SPECIAL_CRATE_DROP").
/// These get no warning, no ring and no place in the count: they scout, pay, mend or help the enemy's own units.
/// A kind that is not in the list, or not known, is warned about.
inline bool harmless( const char *kind )
{
	static const char *const quiet[] =
	{
		"SPECIAL_GPS_SCRAMBLER", "SPECIAL_CRATE_DROP", "SPECIAL_REPAIR_VEHICLES", "SPECIAL_FRENZY",
		"SPECIAL_SPY_SATELLITE", "SPECIAL_SPY_DRONE", "SPECIAL_RADAR_VAN_SCAN", "SPECIAL_CIA_INTELLIGENCE",
		"SPECIAL_CASH_BOUNTY", "SPECIAL_CHANGE_BATTLE_PLANS", "SPECIAL_CLEANUP_AREA", "SPECIAL_COMMUNICATIONS_DOWNLOAD"
	};
	if( kind == nullptr )
		return false;
	const char *own = strstr( kind, "_SPECIAL_" );			// "SLTH_SPECIAL_GPS_SCRAMBLER": a general's own copy of a kind
	if( own != nullptr )
		kind = own + 1;
	for( unsigned i = 0; i < sizeof( quiet ) / sizeof( quiet[0] ); ++i )
		if( strcmp( kind, quiet[i] ) == 0 )
			return true;
	return false;
}

/// "1:05" for 65 seconds. `out` holds at least 8 characters.
inline void clock( int seconds, char *out )
{
	if( seconds < 0 )
		seconds = 0;
	if( seconds > 5999 )
		seconds = 5999;
	const int m = seconds / 60, s = seconds % 60;
	int o = 0;
	if( m >= 10 )
		out[o++] = (char)( '0' + m / 10 );
	out[o++] = (char)( '0' + m % 10 );
	out[o++] = ':';
	out[o++] = (char)( '0' + s / 10 );
	out[o++] = (char)( '0' + s % 10 );
	out[o] = 0;
}

/// The ring of a strike: the size the power's own target cursor shows, kept inside sane limits.
inline float ringRadius( float cursorRadius )
{
	if( cursorRadius <= 0.0f )
		return DEFAULT_RADIUS;
	return cursorRadius < MIN_RADIUS ? MIN_RADIUS : cursorRadius > MAX_RADIUS ? MAX_RADIUS : cursorRadius;
}

struct Strike
{
	float x, y, radius;
	unsigned from, until;			///< game frames
	char name[NAME_CHARS];
};

struct Soon
{
	unsigned id;							///< the weapon's building
	int seconds;
	float x, y;
	char name[NAME_CHARS];
};

struct State
{
	Strike strikes[MAX_STRIKES];
	int strikeCount;
	Soon soon[MAX_SOON];
	int soonCount;
	unsigned told[MAX_SOON];	///< the buildings listed last frame: a new one is worth a siren
	int toldCount;
	unsigned lastFrame;
};

inline void reset( State &state )
{
	state.strikeCount = 0;
	state.soonCount = 0;
	state.toldCount = 0;
	state.lastFrame = 0;
}

/// The one list both sides of the game share: the part that fires powers writes it, the part that draws reads it.
inline State &state( void )
{
	static State s_state = { {}, 0, {}, 0, {}, 0, 0 };
	return s_state;
}

/// Once a frame, before anything else. A frame number that went back is a new match or a loaded game: start clean.
inline void tick( State &state, unsigned frame )
{
	if( frame < state.lastFrame )
		reset( state );
	state.lastFrame = frame;
	int kept = 0;
	for( int i = 0; i < state.strikeCount; ++i )
		if( state.strikes[i].until > frame )
			state.strikes[kept++] = state.strikes[i];
	state.strikeCount = kept;
}

/// A power was fired at a spot. False when it is the same strike again (a power that fires in several steps).
inline bool fired( State &state, const char *name, float x, float y, float radius, unsigned frame, unsigned frames )
{
	char pretty[NAME_CHARS];
	copyName( pretty, name );
	for( int i = 0; i < state.strikeCount; ++i )
	{
		Strike &old = state.strikes[i];
		const float dx = old.x - x, dy = old.y - y;
		if( strcmp( old.name, pretty ) == 0 && dx * dx + dy * dy <= SAME_STRIKE * SAME_STRIKE )
		{
			old.until = frame + frames;
			return false;
		}
	}
	if( state.strikeCount >= MAX_STRIKES )
	{
		for( int i = 1; i < MAX_STRIKES; ++i )		// the oldest leaves
			state.strikes[i - 1] = state.strikes[i];
		state.strikeCount = MAX_STRIKES - 1;
	}
	Strike &strike = state.strikes[state.strikeCount++];
	strike.x = x;
	strike.y = y;
	strike.radius = radius;
	strike.from = frame;
	strike.until = frame + frames;
	copyName( strike.name, pretty );
	return true;
}

/// Before this frame's superweapons are told.
inline void beginSoon( State &state )
{
	state.soonCount = 0;
}

/// An enemy superweapon that is `seconds` from ready. Kept when that is inside the warning time, soonest first.
/// True when its building was not listed last frame: the moment to sound the siren.
inline bool soon( State &state, unsigned id, const char *name, int seconds, float x, float y, int warnSeconds )
{
	if( seconds <= 0 || seconds > warnSeconds )
		return false;
	bool fresh = true;
	for( int i = 0; i < state.toldCount; ++i )
		if( state.told[i] == id )
			fresh = false;
	int at = state.soonCount;
	while( at > 0 && state.soon[at - 1].seconds > seconds )
		--at;
	if( at >= MAX_SOON )
		return fresh;
	const int last = state.soonCount < MAX_SOON ? state.soonCount : MAX_SOON - 1;
	for( int i = last; i > at; --i )
		state.soon[i] = state.soon[i - 1];
	if( state.soonCount < MAX_SOON )
		++state.soonCount;
	Soon &entry = state.soon[at];
	entry.id = id;
	entry.seconds = seconds;
	entry.x = x;
	entry.y = y;
	copyName( entry.name, name );
	return fresh;
}

/// After this frame's superweapons are told: remember who was listed.
inline void endSoon( State &state )
{
	state.toldCount = state.soonCount;
	for( int i = 0; i < state.soonCount; ++i )
		state.told[i] = state.soon[i].id;
}

}	// namespace GXStrikeWarn