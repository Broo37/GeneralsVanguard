/*
**	GeneralsX: units that guard a moving unit stay beside it. One line in <user data>/GXHud.ini:
**
**	  GuardEscort = 1     on, also without the line; 0 is the game as it was.
**
**	Retail sends a guard to the spot where the guarded unit was when the guard set off, lets it arrive, waits for the next
**	look round and sends it off again. Here the spot moves along: the guard keeps the side it is on, aims a little ahead
**	of the guarded unit and drives at its speed once it is beside it. Fighting is untouched: a guard still stops for an
**	enemy in its guard area, and catches up afterwards.
**
**	This header is pure (no engine types): tests/gx/escort_test.cpp compiles it alone. The engine side is
**	AIGuardReturnState in AIGuard.cpp.
*/

#pragma once

#include <cmath>

namespace GXEscort
{

struct Spot
{
	float x = 0.0f;
	float y = 0.0f;
	bool beside = false;		// near enough to drive at the guarded unit's speed
};

const float ROOM = 25.0f;			// free ground kept between the two, over their own sizes
const float REACH = 45.0f;			// how far from the guarded unit a guard still counts as beside it, over their own sizes
const float SLACK = 10.0f;			// further than that behind: as fast as it can
const float LEAD_SECONDS = 1.5f;	// aim this far ahead, so that a guard never arrives while the guarded unit drives
const float MOVING = 3.0f;			// units a second; slower than this is standing

/// Whose guards: a person's, on a unit that can drive away, outside network matches (the file is not part of what players
/// compare). Jets have their own way of guarding.
inline bool escorts( bool on, bool humanPlayer, bool networkMatch, bool guardedCanMove, bool jet )
{
	return on && humanPlayer && !networkMatch && guardedCanMove && !jet;
}

inline bool moving( float speedPerSecond )
{
	return speedPerSecond > MOVING;
}

/// Where a guard should be. (gx, gy) is the guard, (ux, uy) the guarded unit, (vx, vy) its movement in units a second, sizes
/// the two radii together.
inline Spot spot( float gx, float gy, float ux, float uy, float vx, float vy, float sizes )
{
	const float nearest = sizes + ROOM;
	const float furthest = sizes + REACH;
	const float speed = sqrtf( vx * vx + vy * vy );
	float dx = gx - ux;
	float dy = gy - uy;
	float away = sqrtf( dx * dx + dy * dy );
	Spot s;
	s.beside = away <= furthest + SLACK;
	if (away < 1.0f)
	{
		// on top of each other: to the side of the way it drives
		dx = speed > 0.0f ? -vy / speed : 1.0f;
		dy = speed > 0.0f ? vx / speed : 0.0f;
		away = 1.0f;
	}
	const float keep = away < nearest ? nearest : (away > furthest ? furthest : away);
	s.x = ux + dx * (keep / away);
	s.y = uy + dy * (keep / away);
	if (moving( speed ))
	{
		s.x += vx * LEAD_SECONDS;
		s.y += vy * LEAD_SECONDS;
	}
	return s;
}

}	// namespace GXEscort
