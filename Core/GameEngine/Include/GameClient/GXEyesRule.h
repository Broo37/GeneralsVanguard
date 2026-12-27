// GXEyesRule.h
// GeneralsX @feature A unit's eyes: where the camera sits on a unit and how it turns with it. The idea is woshibide's
// first-person build of GeneralsX (GPL-3.0); this is own code on photo mode's camera.
// Pure (no engine types): ci/gxeyesrule_test.cpp compiles it alone. GXPhotoMode.h has the rest.

#pragma once

#include <cmath>

#include "GameClient/GXPhotoRule.h"

namespace GXEyesRule
{

constexpr float LENS = 1.309f;						///< 75 degrees across the picture
constexpr float LENS_CLOSER = 0.349f;			///< 20 degrees: the right button
constexpr float LENS_EASE = 10.0f;				///< a second: how quickly the lens gets there
constexpr float TURN_EASE = 7.0f;					///< a second: a soldier turns on the spot at once, the picture must not jump
constexpr float FIRST_STEP_BACK = 40.0f;
constexpr float STEP_BACK = 1.25f;
constexpr float FARTHEST_BACK = 400.0f;
constexpr float RISE_BACK = 0.25f;				///< behind the unit the camera also looks over it
constexpr float NEAR_PLANE = 2.0f;

inline float eased( float seconds, float rate ) { return 1.0f - std::exp( -seconds * rate ); }

/// The wheel, + is closer. 0 = in the unit's eyes.
inline float stepBack( float back, float notches )
{
	for (; notches < 0.0f; notches += 1.0f)
		back = back <= 0.0f ? FIRST_STEP_BACK : back * STEP_BACK;
	for (; notches > 0.0f; notches -= 1.0f)
		back = back <= FIRST_STEP_BACK * 1.01f ? 0.0f : back / STEP_BACK;
	return back > FARTHEST_BACK ? FARTHEST_BACK : back;
}

/// Where the wheel would come to rest behind a tank this long.
inline float behindTank( float half )
{
	float back = FIRST_STEP_BACK;
	while (back < half * 5.0f)
		back *= STEP_BACK;
	return back;
}

/// The unit turned: the picture turns along, what the mouse added stays. `followed` is the unit's heading the picture is at.
inline void turnAlong( GXPhotoRule::Pose &p, float &followed, float unitHeading, float seconds )
{
	const float part = GXPhotoRule::wrapped( unitHeading - followed ) * eased( seconds, TURN_EASE );
	followed = GXPhotoRule::wrapped( followed + part );
	p.heading = GXPhotoRule::wrapped( p.heading + part );
}

/// Looks where the unit looks, a little down.
inline void lookAhead( GXPhotoRule::Pose &p, float &followed, float unitHeading )
{
	followed = p.heading = GXPhotoRule::wrapped( unitHeading );
	p.tilt = -0.05f;
}

inline void ease( float &lens, float wanted, float seconds ) { lens += (wanted - lens) * eased( seconds, LENS_EASE ); }

/// Puts the camera at the eye, or `back` behind it along where it looks.
inline void sit( GXPhotoRule::Pose &p, float x, float y, float z, float back )
{
	float f[3];
	GXPhotoRule::forwardOf( p, f );
	p.x = x - f[0] * back;
	p.y = y - f[1] * back;
	p.z = z - f[2] * back + back * RISE_BACK;
}

/// How high the eye is over the unit's feet: a soldier's under the top of the head, a pilot's in the middle (over the rotor
/// the aircraft would hang under the picture's edge from behind), on anything else just over the roof.
inline float eyeHeight( float tall, bool soldier, bool aircraft )
{
	return soldier ? tall * 0.85f : aircraft ? tall * 0.5f : tall + 3.0f;
}

}  // namespace GXEyesRule
