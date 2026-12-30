/*
**	GeneralsX: every vehicle of an attacking group finds its own firing spot. One line in <user data>/GXHud.ini:
**
**	  GroupsAllFire = 1     on, also without the line; 0 is the game as it was.
**
**	Retail cuts a vehicle's way short behind the friends that stand on it and never looks whether the end is still in range:
**	the back of a group waits behind its front for good. Here the search goes on to a spot that is free, has a free way to it
**	and lies out of the group's own fire; of the spots along that way it takes the outermost. Free means that no friend stands
**	there and none is on its way there.
**
**	This header is pure (no engine types): tests/gx/all_fire_test.cpp compiles it alone. The engine side is
**	Pathfinder::findAttackPath in AIPathfind.cpp and AIUpdateInterface::computeAttackPath in AIUpdate.cpp.
*/

#pragma once

#include <cmath>

namespace GXAllFire
{

const float NEAREST = 0.8f;			// of the range: no nearer to the target than this (a tank fires 150 far, a fuel-air blast is 100 wide)
const float BEHIND = -0.26f;		// cosine of the angle between where it comes from and the spot, seen from the target (105 degrees)
const float CELL = 10.0f;				// a path cell

/// Two vehicles of so many path cells across, this far apart: do they have room? The game itself keeps the sum of the two
/// halves between them, rounded to cells; a little less counts too.
inline bool apart( float dx, float dy, int cellsA, int cellsB )
{
	const float room = 0.5f * CELL * (float)(cellsA + cellsB) - 2.0f;
	return dx * dx + dy * dy >= room * room;
}

/// Is a place kept out of, for a vehicle that comes from (fromX, fromY)? All from the target; range is how far it can fire.
/// A vehicle that already stands nearer than that is not held to it.
inline bool inTheFire( float x, float y, float fromX, float fromY, float range )
{
	const float nearest = NEAREST * range;
	const float from = sqrtf( fromX * fromX + fromY * fromY );
	if (from <= nearest)
		return false;
	const float away = sqrtf( x * x + y * y );
	return away < nearest || x * fromX + y * fromY < BEHIND * away * from;
}

}	// namespace GXAllFire
