// GXSupplyWarn.h
// GeneralsX @feature A warning before the money stops. Retail only speaks when a supply truck finds its pile empty. This looks
// at every supply pile within REACH of one of the player's own supply centres every SCAN_SECONDS and says once when a pile has
// LOW_MONEY or less left, and once when it has run out, each time with a radar ping on the pile. It only reads what the match
// already holds and shows a line: nothing in the match changes, so it runs in every match the player plays in.
// The first look in a match, or after a load, is silent: piles that are low already are only noted.
// `SupplyWarn = 1` in GXHud.ini: 0 = off. The code is in GXSupplyWarn.inl (InGameUI.cpp).

#pragma once

#include <cstdlib>

namespace GXSupplyWarnRule
{

constexpr int LOW_MONEY = 3000;				///< "running low" from here down, in dollars
constexpr float REACH = 450.0f;				///< a pile this close to a supply centre is one the player uses, in map units
constexpr int SCAN_SECONDS = 2;

enum State { FINE, LOW, EMPTY };
enum Say { NOTHING, SAY_LOW, SAY_EMPTY };

inline int probeLow()		// PROBE ONLY: XX_SUPPLY_LOW moves the line, so a full pile counts as low in a test
{
	static const char *const text = getenv( "XX_SUPPLY_LOW" );
	return text != nullptr ? atoi( text ) : LOW_MONEY;
}

inline State stateOf( int money )
{
	return money <= 0 ? EMPTY : money <= probeLow() ? LOW : FINE;
}

/// What to say when a pile goes from one state to another. A pile that fills up again is told of anew when it sinks.
constexpr Say say( State before, State now )
{
	return now == before ? NOTHING : now == EMPTY ? SAY_EMPTY : ( now == LOW && before == FINE ) ? SAY_LOW : NOTHING;
}

/// A pile that is no longer on the map: the game takes away a pile when its last box is gone. One that was not low
/// went some other way (a map script), and nothing is said.
constexpr Say gone( State before )
{
	return before == LOW ? SAY_EMPTY : NOTHING;
}

constexpr bool inReach( float dx, float dy )
{
	return dx * dx + dy * dy <= REACH * REACH;
}

/// Is it time to look again? A clock that went back belongs to another match.
constexpr bool due( unsigned frame, unsigned last, int ticksPerSecond )
{
	return frame < last || frame - last >= (unsigned)( SCAN_SECONDS * ticksPerSecond );
}

}  // namespace GXSupplyWarnRule

extern void gxSupplyWarnUpdate();		///< once per client update
extern void gxSupplyWarnReset();		///< the match is over, or another one was loaded
