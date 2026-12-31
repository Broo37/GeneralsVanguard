/*
**	GeneralsX: a plane that is shot down skids over the ground before it breaks up. One line in <user data>/GXHud.ini:
**
**	  PlaneSkid = 1     the same as no line; 0 is the game as it was: a burnt wreck takes the place of the plane 0.2 s after
**	                    it came down, and stops soon.
**
**	Only how the crash looks: nothing is hurt or pushed by a sliding plane. It is switched off in network matches, because
**	the wreck ends up at another spot and that file is not part of what players compare.
**
**	This header is pure (no engine types): tests/gx/plane_skid_test.cpp compiles it alone. The engine side is
**	JetSlowDeathBehavior.cpp. Lengths are world units, times are seconds, angles are radians.
*/

#pragma once

#include <cmath>

namespace GXPlaneSkid
{

const float PI_F = 3.14159265f;

const float SLOWEST = 30.0f;				///< slower than this over the ground there is nothing to slide with
const float FASTEST = 150.0f;				///< the fastest jets would slide right across the screen
const float KEPT = 0.85f;						///< the part of its speed a plane keeps when it hits the ground
const float SLOWS_BY = 50.0f;				///< speed lost every second
const float SHORTEST = 0.6f;				///< seconds
const float LONGEST = 2.6f;
const float LEAST_TURN = 0.26f;			///< how far it swings round on its belly, 15 to 50 degrees
const float MOST_TURN = 0.87f;
const float WING_DRAGS = 0.07f;			///< it ends up leaning on one wing, 4 degrees

/// One slide, decided when the plane comes down.
struct Slide
{
	float speed;			///< when it starts; it falls to 0 in a straight line
	float seconds;		///< how long it lasts; 0 = no slide
	float turn;				///< how far it has swung round at the end, + is to the left
	float roll;				///< how it lay in the air when it came down
	float pitch;
	float level;			///< seconds until it lies on its belly
};

/// An angle as -PI to PI.
inline float wrapped( float a )
{
	while (a > PI_F)
		a -= 2.0f * PI_F;
	while (a < -PI_F)
		a += 2.0f * PI_F;
	return a;
}

/// @param speed over the ground, units a second  @param id any number that belongs to this plane: says which way it swings
inline Slide plan( float speed, float roll, float pitch, unsigned int id )
{
	Slide s = { 0.0f, 0.0f, 0.0f, wrapped( roll ), wrapped( pitch ), 0.0f };
	if (!(speed >= SLOWEST))		// also not a number
		return s;

	s.speed = (speed > FASTEST ? FASTEST : speed) * KEPT;
	s.seconds = s.speed / SLOWS_BY;
	if (s.seconds < SHORTEST)
		s.seconds = SHORTEST;
	if (s.seconds > LONGEST)
		s.seconds = LONGEST;

	const unsigned int mixed = (id * 2654435761u) >> 16;
	s.turn = LEAST_TURN + (MOST_TURN - LEAST_TURN) * (float)(mixed & 255) / 255.0f;
	if (mixed & 256)
		s.turn = -s.turn;

	s.level = 0.2f + 0.45f * std::fabs( s.roll ) / PI_F;		// from its back it needs longer to roll over
	return s;
}

/// How much of the slide is done, 0 to 1: quick at first, as the speed falls to nothing.
inline float done( const Slide &s, float t )
{
	if (s.seconds <= 0.0f || t >= s.seconds)
		return 1.0f;
	if (t <= 0.0f)
		return 0.0f;
	const float part = t / s.seconds;
	return part * (2.0f - part);
}

/// How far it has slid after t seconds.
inline float distance( const Slide &s, float t )
{
	return 0.5f * s.speed * s.seconds * done( s, t );
}

/// 1 when it comes down, 0 once it lies on its belly; no jerk at either end.
inline float unlevel( const Slide &s, float t )
{
	if (s.level <= 0.0f || t >= s.level)
		return 0.0f;
	if (t <= 0.0f)
		return 1.0f;
	const float part = t / s.level;
	return 1.0f - part * part * (3.0f - 2.0f * part);
}

/// How it lies after t seconds: the roll it came down with, then rocking a little and leaning on the wing it swings to.
inline float rollAt( const Slide &s, float t )
{
	const float gone = 1.0f - unlevel( s, t );
	const float lean = s.turn < 0.0f ? WING_DRAGS : -WING_DRAGS;
	const float rock = 0.10f * std::sin( 9.0f * t ) * (1.0f - done( s, t ));
	return s.roll * (1.0f - gone) + (lean + rock) * gone;
}

inline float pitchAt( const Slide &s, float t )
{
	return s.pitch * unlevel( s, t );
}

inline float turnAt( const Slide &s, float t )
{
	return s.turn * done( s, t );
}

/// How much dust and how many sparks, 1 to 0 with the speed.
inline float strength( const Slide &s, float t )
{
	if (s.seconds <= 0.0f || t >= s.seconds)
		return 0.0f;
	return t <= 0.0f ? 1.0f : 1.0f - t / s.seconds;
}

}	// namespace GXPlaneSkid