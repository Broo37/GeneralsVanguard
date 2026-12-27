// GXDriveRule.h
// GeneralsX @feature Drive a tank: how the one the player drives speeds up, brakes, rolls out and turns. Every number of the
// tank itself (speed, speeding up, braking, turning) is the game's, a tick at a time, wounds and upgrades counted.
// Pure (no engine types): ci/gxdriverule_test.cpp compiles it alone. GXDriveTank.inl has the rest. The keys are GXFootRule's.

#pragma once

#include <cmath>

#include "GameLogic/GXFootRule.h"

namespace GXDriveRule
{

constexpr float BACK_SPEED = 0.5f;				///< of the tank's own speed
constexpr float ROLL_OUT = 0.9f;					///< seconds from full speed to a stop with no key held
constexpr float HARD_BRAKE = 0.35f;				///< seconds, with the brake or the other key
constexpr float QUICKEST = 0.25f;					///< seconds to full speed at the least, some tanks in the INI need none
constexpr float SLOWEST = 3.0f;						///< and at the most
constexpr float TURN_UP = 0.25f;					///< seconds to the full turn: a tap turns a little
constexpr float TURN_AT_SPEED = 0.6f;			///< of the turn is left on tracks at full speed
constexpr float WHEELS_GRIP = 0.25f;			///< of the speed: from there on wheels turn at their full rate
constexpr float STRAIGHTEN = 6.0f;				///< a second: how it comes to the angle it should have
constexpr float ON_TARGET = 0.05f;				///< radians, about 3 degrees: the barrel is there
constexpr float HALF_TURN = 3.14159265f;

/// What the tank can do, a tick.
struct Tank
{
	float speed, faster, brake, turn;
	bool wheels;
};

inline float to( float from, float wanted, float most )
{
	return wanted > from + most ? from + most : wanted < from - most ? from - most : wanted;
}

/// The speed after this tick, back is below 0. `ticks` a second.
inline float speed( float now, int keys, const Tank &t, float ticks )
{
	const bool ahead = (keys & GXFootRule::AHEAD) != 0, back = (keys & GXFootRule::BACK) != 0;
	const float hard = t.speed / (HARD_BRAKE * ticks);
	if (keys & GXFootRule::JUMP)
		return to( now, 0.0f, hard );
	if (ahead == back)
	{
		const float roll = t.speed / (ROLL_OUT * ticks);
		return to( now, 0.0f, t.brake > 0.0f && t.brake < roll ? t.brake : roll );
	}
	if ((ahead && now < 0.0f) || (back && now > 0.0f))
		return to( now, 0.0f, hard );
	const float quick = t.speed / (QUICKEST * ticks), slow = t.speed / (SLOWEST * ticks);
	const float faster = t.faster > quick ? quick : t.faster < slow ? slow : t.faster;
	const float wanted = ahead ? t.speed : -t.speed * BACK_SPEED;
	// wounded in full drive: down to the new top speed, not at once
	return std::fabs( now ) > std::fabs( wanted ) ? to( now, wanted, hard ) : to( now, wanted, faster );
}

/// The most it can turn a tick at this speed. On wheels nothing when it stands.
inline float mostTurn( float speed, const Tank &t )
{
	if (t.speed <= 0.0f)
		return 0.0f;
	float part = std::fabs( speed ) / t.speed;
	part = part > 1.0f ? 1.0f : part;
	if (!t.wheels)
		return t.turn * (1.0f - (1.0f - TURN_AT_SPEED) * part);
	return t.turn * (part > WHEELS_GRIP ? 1.0f : part / WHEELS_GRIP);
}

/// The turn after this tick by the keys, + is left. Wheels steer the other way round when it rolls back, as a car does.
inline float turn( float now, float speed, int keys, const Tank &t, float ticks )
{
	const int left = ((keys & GXFootRule::LEFT) ? 1 : 0) - ((keys & GXFootRule::RIGHT) ? 1 : 0);
	const float most = mostTurn( speed, t ), way = t.wheels && speed < 0.0f ? -1.0f : 1.0f;
	const float next = to( now, left * most * way, t.turn / (TURN_UP * ticks) );
	return next > most ? most : next < -most ? -most : next;
}

/// The turn after this tick to an angle that is `off` away, + is left. It slows down before it is there.
inline float turnTo( float now, float speed, float off, const Tank &t, float ticks )
{
	const float most = mostTurn( speed, t ), up = t.turn / (TURN_UP * ticks), away = std::fabs( off );
	float wanted = away * STRAIGHTEN / ticks;
	const float stops = std::sqrt( 2.0f * up * away ) * 0.8f;
	wanted = wanted > stops ? stops : wanted;
	wanted = wanted > most ? most : wanted;
	const float next = to( now, off < 0.0f ? -wanted : wanted, up );
	return next > most ? most : next < -most ? -most : next;
}

/// May the tank go there? `in`: how many cells under it are blocked where it stands, `there`: at the next spot; the middle ones
/// the same. One that stands in a wall already (just out of a factory) may go wherever it is not worse.
inline bool fits( int in, int there, bool middleIn, bool middleThere )
{
	return there <= in && (!middleThere || middleIn);
}

/// The width the game's own path search uses for this tank, in cells: from `low` to `high` around its cell, both in it.
inline void width( float radius, float cell, int &low, int &high, bool &middle )
{
	float across = 2.0f * radius;
	if (across > cell && across < 2.0f * cell)
		across = 2.0f * cell;
	int n = (int)std::floor( across / cell + 0.3f );
	n = n < 1 ? 1 : n;
	middle = (n & 1) != 0;
	n /= 2;
	if (n > 2)
	{
		n = 2;
		middle = true;
	}
	low = -n;
	high = middle ? n : n - 1;
}

inline bool onTarget( float off, float slack ) { return std::fabs( off ) <= (slack > ON_TARGET ? slack : ON_TARGET); }

}  // namespace GXDriveRule
