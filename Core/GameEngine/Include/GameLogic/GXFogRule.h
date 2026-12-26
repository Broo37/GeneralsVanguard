// GeneralsX: orders into the fog: who may be sent at a building that the fog has taken back, judged on the picture the
// player still sees of it and never on the building itself. It may have been destroyed, sold, captured or emptied since,
// and nothing may tell the player so before one of their units gets there.
//
// The idea and its rules follow Zero Hour Reforged (olcayseygan, GPL-3.0). The code is our own.
//
// Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <vector>

namespace GXFogRule
{

enum Order
{
	NONE,
	GATHER,						///< a supply pile
	ATTACK,
	CAPTURE
};

enum Side { ENEMY, NEUTRAL, ALLY };

/// The building as the player last saw it.
struct Picture
{
	bool building = false;
	Side side = NEUTRAL;
	bool beingBuilt = false;
	bool supplies = false;			///< a supply pile with something left in it
	bool manned = false;				///< somebody is seen inside
	bool looksHarmless = false;	///< an enemy hides in it and it still shows its old owner
	bool untouchable = false;		///< cannot be attacked
	bool capturable = false;
	bool immune = false;				///< cannot be captured, not even an enemy's
};

struct Unit
{
	bool mobile = false;
	bool hauler = false;
	bool freeToHaul = false;		///< a Chinook full of men is not
	bool canHurt = false;				///< one of its weapons does damage to that kind of building
	bool canCapture = false;
	bool captureReady = false;
};

/// Is the unit made for this work, whatever the building has become?
inline bool madeFor( Order order, const Unit &unit )
{
	switch (order)
	{
		case GATHER: return unit.mobile && unit.hauler;
		case ATTACK: return unit.mobile && unit.canHurt;
		case CAPTURE: return unit.mobile && unit.canCapture;
		default: return false;
	}
}

inline bool can( Order order, const Unit &unit, const Picture &seen )
{
	if (!seen.building || !madeFor( order, unit ))
		return false;

	switch (order)
	{
		case GATHER:
			return seen.supplies && seen.side != ENEMY && !seen.beingBuilt && unit.freeToHaul;
		case ATTACK:
			return seen.side == ENEMY && !seen.looksHarmless && !seen.untouchable;
		case CAPTURE:
			return ( seen.side == ENEMY || ( seen.side == NEUTRAL && seen.capturable ) ) && !seen.immune && !seen.looksHarmless
				&& !seen.beingBuilt && !seen.manned && unit.captureReady;
		default:
			return false;
	}
}

/// What a click does, in the order the game itself has for a building in sight: gather when every selected unit can,
/// attack when one can, else capture. With the capture button armed it is a capture or nothing.
inline Order choose( const std::vector<Unit> &units, const Picture &seen, bool captureArmed )
{
	bool allGather = !units.empty(), anyAttack = false, anyCapture = false;
	for (const Unit &unit : units)
	{
		allGather = allGather && can( GATHER, unit, seen );
		anyAttack = anyAttack || can( ATTACK, unit, seen );
		anyCapture = anyCapture || can( CAPTURE, unit, seen );
	}
	if (captureArmed)
		return anyCapture ? CAPTURE : NONE;
	return allGather ? GATHER : anyAttack ? ATTACK : anyCapture ? CAPTURE : NONE;
}

/// The building as it really is when the order runs.
struct Truth
{
	bool standing = false;			///< there, alive and not being sold
	Side side = NEUTRAL;
	bool supplies = false;
};

/// FALSE sends the units to its spot instead, where the player finds out. A capture is asked of each unit.
inline bool orderStillWorks( Order order, const Truth &now )
{
	if (!now.standing)
		return false;
	return order == ATTACK ? now.side == ENEMY : order == GATHER ? now.supplies && now.side != ENEMY : true;
}

} // namespace GXFogRule
