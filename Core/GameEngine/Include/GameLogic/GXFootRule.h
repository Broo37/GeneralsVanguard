// GXFootRule.h
// GeneralsX @feature Play a soldier: how the one the player walks speeds up, jumps, falls and slides along a wall. After
// woshibide's first-person build of GeneralsX (github.com/woshibide/generals, GPL-3.0), FirstPersonKinematics.h.
// Pure (no engine types): ci/gxfootrule_test.cpp compiles it alone. GXPlaySoldier.h has the rest.

#pragma once

#include <cmath>

namespace GXFootRule
{

/// What the player holds down, one number in the order.
/// A tank brakes with JUMP, and STEER turns it to the heading in the order.
enum Button { ON = 1, AHEAD = 2, BACK = 4, LEFT = 8, RIGHT = 16, RUN = 32, JUMP = 64, FIRE = 128, STEER = 256 };

constexpr int STEPS_A_SECOND = 120;				///< whatever the match's own tick is, 30 or 60
constexpr float STEP = 1.0f / STEPS_A_SECOND;
constexpr float RUN_SPEED = 1.5f;					///< of the soldier's own speed
constexpr float SPEED_UP = 10.0f;					///< the own speed is reached in a tenth of a second
constexpr float SPEED_UP_AIR = 1.2f;
constexpr float GRAVITY = 133.3f;
constexpr float JUMP_HEIGHT = 6.5f;
constexpr float STEP_UP = 3.0f;						///< higher is a wall
constexpr float CLIMB = 10.5f;							///< what a jump gets over: fences and sandbag walls are 10 high in the INI
constexpr float FLATTEST_WALL = 0.65f;		///< the ground's normal, up: steeper is no way up
constexpr int CLIMB_STEPS = 40;

struct Way { float x, y; };

/// The keys turned to where the player looks, length 1, or 0 with none.
inline Way way( int buttons, float sinYaw, float cosYaw )
{
	const int ahead = ((buttons & AHEAD) ? 1 : 0) - ((buttons & BACK) ? 1 : 0);
	const int left = ((buttons & LEFT) ? 1 : 0) - ((buttons & RIGHT) ? 1 : 0);
	const float k = ahead != 0 && left != 0 ? 0.70710678f : 1.0f;
	const Way w = { (ahead * cosYaw - left * sinYaw) * k, (ahead * sinYaw + left * cosYaw) * k };
	return w;
}

/// Runs only ahead. `own` is the speed the soldier has in the game.
inline float speed( int buttons, float own )
{
	return own * ((buttons & RUN) && (buttons & AHEAD) && !(buttons & BACK) ? RUN_SPEED : 1.0f);
}

/// One step nearer to the speed wanted.
inline void speedUp( float &vx, float &vy, Way w, float wanted, float own, bool inAir )
{
	const float dx = w.x * wanted - vx, dy = w.y * wanted - vy;
	const float off = std::sqrt( dx * dx + dy * dy );
	const float most = own * (inAir ? SPEED_UP_AIR : SPEED_UP) * STEP;
	const float k = off > most ? most / off : 1.0f;
	vx += dx * k;
	vy += dy * k;
}

inline float jumpSpeed() { return std::sqrt( 2.0f * GRAVITY * JUMP_HEIGHT ); }

/// One step of a jump or a fall. Returns how high the feet are over the floor then, 0 = landed.
inline float fall( float feet, float floor, float &vz )
{
	feet += (vz - 0.5f * GRAVITY * STEP) * STEP;
	vz -= GRAVITY * STEP;
	if (feet > floor)
		return feet - floor;
	vz = 0.0f;
	return 0.0f;
}

inline bool canStep( float rise, float normalUp ) { return rise <= STEP_UP && (rise <= 0.0f || normalUp >= FLATTEST_WALL); }

/// The way is blocked: what is left of it along the wall. `go(dx,dy)` moves if it can.
template <typename Go>
void slide( float &vx, float &vy, Go go )
{
	if (!go( vx * STEP, 0.0f ))
		vx = 0.0f;
	if (!go( 0.0f, vy * STEP ))
		vy = 0.0f;
}

/// A climb over something low, `part` 0..1 of its time: how far across, and how high over the line between both ends.
inline void climb( float part, float over, float &across, float &up )
{
	const float a = (part - 0.25f) * 2.0f;
	across = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
	const float edge = 4.0f * (part < 0.5f ? part : 1.0f - part);
	up = (edge < 1.0f ? edge : 1.0f) * over;
}

/// A spot past the weapon's reach is drawn in along the way to it, so a shot always goes off. TRUE = it was.
inline bool reach( float fromX, float fromY, float range, float &x, float &y )
{
	const float dx = x - fromX, dy = y - fromY;
	const float far2 = dx * dx + dy * dy, most = range * 0.95f;
	if (far2 <= most * most)
		return false;
	const float k = most / std::sqrt( far2 );
	x = fromX + dx * k;
	y = fromY + dy * k;
	return true;
}

}  // namespace GXFootRule
