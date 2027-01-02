// GeneralsX @feature Auto repair: a builder of the player's that stands idle goes to repair a damaged building of his nearby,
// once the shooting at it has stopped. The rules only, no engine: tests/gx/auto_repair_test.cpp.
//
//   GXHud.ini  AutoRepair = 0   builders wait for an order, as before (the game's own short "bored" repair stays)
//
// The order is the player's own repair order (MSG_DO_REPAIR), sent by the client (GXAutoRepair.inl), so a replay plays it
// again. Solo games only.

#pragma once

namespace GXAutoRepairRule
{

constexpr float RANGE = 700.0f;					///< a builder looks this far around itself
constexpr float HURT_BELOW = 0.9f;				///< scratches are left alone
constexpr unsigned QUIET_FRAMES = 150;		///< 5 s without a hit before anybody is sent
constexpr unsigned CLAIM_FRAMES = 90;			///< an order just sent counts as "somebody is on it" this long
constexpr int MOST_ORDERS = 2;						///< per look (once a second)

inline bool hurt( float health, float maxHealth )
{
	return maxHealth > 0.0f && health > 0.0f && health < maxHealth * HURT_BELOW;
}

/// No hit for QUIET_FRAMES. `everHit` false = never hit (damage from something that leaves no mark): quiet.
inline bool quiet( unsigned nowFrame, bool everHit, unsigned lastHitFrame )
{
	return !everHit || ( nowFrame >= lastHitFrame && nowFrame - lastHitFrame >= QUIET_FRAMES );
}

struct Spot
{
	float x, y;
	unsigned id;
};

inline bool taken( unsigned id, const unsigned *claimed, int claimedCount )
{
	for( int i = 0; i < claimedCount; ++i )
		if( claimed[ i ] == id )
			return true;
	return false;
}

/// The nearest target within `range` of `from` that nobody has claimed, or -1.
inline int nearest( const Spot &from, const Spot *targets, int count, const unsigned *claimed, int claimedCount, float range )
{
	int best = -1;
	float bestSqr = range * range;
	for( int i = 0; i < count; ++i )
	{
		if( taken( targets[ i ].id, claimed, claimedCount ) )
			continue;
		const float dx = targets[ i ].x - from.x, dy = targets[ i ].y - from.y, sqr = dx * dx + dy * dy;
		if( sqr <= bestSqr )
		{
			best = i;
			bestSqr = sqr;
		}
	}
	return best;
}

}
