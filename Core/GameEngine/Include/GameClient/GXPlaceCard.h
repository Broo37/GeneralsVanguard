// GeneralsX @feature The placement card: while a building is being placed, a small card at the mouse tells what the
// player's power will be once it stands, and how many of his armed structures reach the spot (ground and air).
// The rules only, no engine: tests/gx/place_card_test.cpp.
//
//   GXHud.ini  PlacePower = 0   no power line
//              PlaceCover = 0   no cover line, and no faint rings of the neighbours while something unarmed is placed
//
// Display only: nothing here writes game state. The cover is counted where the range rings are collected
// (W3DDevice/GameClient/GXRangeRings.h), which knows every structure's reach, and read by the HUD through state().

#pragma once

#include <cstddef>
#include <cwchar>

namespace GXPlaceCardRule
{

/// What a player makes and what his buildings use.
struct Power
{
	int make;
	int use;
};

inline int spare( const Power &power ) { return power.make - power.use; }

/// A template's energy is what it makes when above zero, and what it uses when below.
inline Power after( Power now, int energy )
{
	if( energy > 0 )
		now.make += energy;
	else
		now.use -= energy;
	return now;
}

/// A building that neither makes nor uses power has no power line.
inline bool powerLine( int energy ) { return energy != 0; }

enum Mood { GOOD, WARN, BAD };

/// The game is short of power when it uses more than it makes; with nothing to spare the next building does it.
inline Mood powerMood( const Power &then )
{
	const int left = spare( then );
	return left < 0 ? BAD : left == 0 ? WARN : GOOD;
}

/// "+12", "0", "-3"
inline void signedNumber( wchar_t *out, size_t size, int value )
{
	if( value > 0 )
		swprintf( out, size, L"+%d", value );
	else
		swprintf( out, size, L"%d", value );
}

/// Armed structures of the player's own that reach a spot.
struct Cover
{
	int ground;
	int air;
};

/// Does something `dx, dy` away, reaching `reach` (its body included), reach the spot?
inline bool covers( float dx, float dy, float reach )
{
	return reach > 0.0f && dx * dx + dy * dy <= reach * reach;
}

inline Mood coverMood( const Cover &cover )
{
	if( cover.ground > 0 && cover.air > 0 )
		return GOOD;
	return WARN;		// no cover is a fact to know, not a mistake: a first building has none
}

/// The card's edge: the worst of its lines.
inline Mood worst( Mood a, Mood b ) { return a > b ? a : b; }

/// What the ring collector counted for the HUD.
struct State
{
	bool coverOn;						///< the HUD's switch, for the collector
	bool have;							///< `cover` was counted at `stampMs`
	Cover cover;
	unsigned int stampMs;
};

inline State &state( void )
{
	static State s_state = { false, false, { 0, 0 }, 0 };
	return s_state;
}

/// A count older than a few frames belongs to another spot.
inline bool fresh( const State &st, unsigned int nowMs )
{
	return st.have && nowMs - st.stampMs < 300;
}

} // namespace GXPlaceCardRule
