// GXPhotoRule.h
// GeneralsX @feature Photo mode: how the free camera turns, flies and zooms. The idea follows the freecam of Zero Hour
// Reforged (olcayseygan, GPL-3.0); this is own code.
// Pure (no engine types): ci/gxphotorule_test.cpp compiles it alone. GXPhotoMode.h has the rest.

#pragma once

#include <cmath>

namespace GXPhotoRule
{

struct Pose
{
	float x, y, z;		///< the eye
	float heading;		///< radians, 0 looks along +x, a turn to the left is positive
	float tilt;				///< radians, 0 is level, up is positive
	float lens;				///< radians, across the picture
};

constexpr float HALF_TURN = 3.14159265f;
constexpr float STEEPEST = 1.5533f;				///< 89 degrees: straight up has no "up" side
constexpr float LENS_LONG = 0.1745f;			///< 10 degrees
constexpr float LENS_WIDE = 1.7453f;			///< 100 degrees
constexpr float TURN_PER_PIXEL = 0.0025f;
constexpr float LENS_PER_NOTCH = 0.9f;
constexpr float EYE_FLOOR = 6.0f;					///< the eye stays this far above the ground
constexpr float EYE_CEILING = 3000.0f;
constexpr float PAST_THE_EDGE = 600.0f;

inline float clampTo( float v, float lo, float hi ) { return v < lo ? lo : v > hi ? hi : v; }

inline float wrapped( float angle )
{
	while (angle > HALF_TURN) angle -= 2.0f * HALF_TURN;
	while (angle < -HALF_TURN) angle += 2.0f * HALF_TURN;
	return angle;
}

inline void forwardOf( const Pose &p, float out[3] )
{
	const float level = std::cos( p.tilt );
	out[0] = level * std::cos( p.heading );
	out[1] = level * std::sin( p.heading );
	out[2] = std::sin( p.tilt );
}

/// Looks along a direction of length 1, as the player's camera does when photo mode starts.
inline void lookAlong( Pose &p, float dx, float dy, float dz )
{
	p.heading = std::atan2( dy, dx );
	p.tilt = clampTo( std::asin( clampTo( dz, -1.0f, 1.0f ) ), -STEEPEST, STEEPEST );
}

/// The mouse moved by so many pixels, + is right and down. A long lens turns slower, so the picture moves the same.
inline void turn( Pose &p, float right, float down, float normalLens )
{
	const float k = TURN_PER_PIXEL * (normalLens > 0.0f ? p.lens / normalLens : 1.0f);
	p.heading = wrapped( p.heading - right * k );
	p.tilt = clampTo( p.tilt - down * k, -STEEPEST, STEEPEST );
}

/// The wheel, + is a closer picture.
inline void zoom( Pose &p, float notches )
{
	p.lens = clampTo( p.lens * std::pow( LENS_PER_NOTCH, notches ), LENS_LONG, LENS_WIDE );
}

/// World units a second: slow beside a tank, quick high over the map.
inline float speedAt( float aboveGround, bool fast, bool slow )
{
	const float plain = clampTo( aboveGround * 1.2f, 60.0f, 800.0f );
	return plain * (fast ? 3.0f : 1.0f) * (slow ? 0.25f : 1.0f);
}

/// A hitch is no reason to jump across the map.
inline float stepSeconds( double passed )
{
	return passed <= 0.0 ? 0.0f : passed > 0.1 ? 0.1f : (float)passed;
}

/// Each of ahead, right and up is -1, 0 or 1. Ahead is where the camera looks, up is the sky.
inline void fly( Pose &p, int ahead, int right, int up, float distance )
{
	float f[3];
	forwardOf( p, f );
	float m[3] = { f[0] * ahead + std::sin( p.heading ) * right, f[1] * ahead - std::cos( p.heading ) * right, f[2] * ahead + (float)up };
	const float len = std::sqrt( m[0] * m[0] + m[1] * m[1] + m[2] * m[2] );
	if (len < 0.001f)
		return;
	p.x += m[0] / len * distance;
	p.y += m[1] / len * distance;
	p.z += m[2] / len * distance;
}

/// Not under the ground, not out of the world.
inline void keepOver( Pose &p, float ground )
{
	p.z = clampTo( p.z, ground + EYE_FLOOR, ground + EYE_CEILING );
}

inline void keepNear( Pose &p, float loX, float loY, float hiX, float hiY )
{
	p.x = clampTo( p.x, loX - PAST_THE_EDGE, hiX + PAST_THE_EDGE );
	p.y = clampTo( p.y, loY - PAST_THE_EDGE, hiY + PAST_THE_EDGE );
}

/// From here on things are drawn. The game's own 10 cuts into the ground under a low camera.
inline float nearPlane( float aboveGround ) { return clampTo( aboveGround * 0.4f, 2.0f, 10.0f ); }

/// The distance to the farthest corner of the drawn ground.
inline float farthest( const Pose &p, float loX, float loY, float hiX, float hiY, float lowest )
{
	const float dx = std::fmax( std::fabs( p.x - loX ), std::fabs( p.x - hiX ) );
	const float dy = std::fmax( std::fabs( p.y - loY ), std::fabs( p.y - hiY ) );
	const float dz = p.z - lowest;
	return std::sqrt( dx * dx + dy * dy + dz * dz );
}

}  // namespace GXPhotoRule
