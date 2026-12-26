// Checks of GameLogic/GXDriveRule.h on its own (test-drive-rule.yml). Not part of Generals Vanguard.

#include "GameLogic/GXDriveRule.h"

#include <cstdio>
#include <initializer_list>

using namespace GXDriveRule;
using namespace GXFootRule;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static bool about( float a, float b, float slack = 0.001f ) { return std::fabs( a - b ) <= slack; }

static void drives( float ticks )
{
	// a Crusader (40 a second, 90 a second faster, 180 degrees), an Overlord (20, 15, 60) and a Humvee
	const Tank crusader = { 40 / ticks, 90 / ticks / ticks, 1000, HALF_TURN / ticks, false };
	const Tank overlord = { 20 / ticks, 15 / ticks / ticks, 1000, HALF_TURN / 3 / ticks, false };
	const Tank humvee = { 60 / ticks, 180 / ticks / ticks, 1000, HALF_TURN / ticks, true };
	const int second = (int)ticks;

	// ahead: its own top speed, no more, after the time its own number says
	float v = 0;
	int n = 0;
	while (v < crusader.speed && n < 10 * second) { v = GXDriveRule::speed( v, AHEAD, crusader, ticks ); ++n; }
	CHECK( v == crusader.speed && about( n / ticks, 40.0f / 90, 0.05f ) );
	for (int i = 0; i < second; ++i) v = GXDriveRule::speed( v, AHEAD, crusader, ticks );
	CHECK( v == crusader.speed );

	// no key: it rolls out; the brake is quicker; back brakes first and then goes half as fast
	n = 0;
	for (float w = v; w > 0; ++n) w = GXDriveRule::speed( w, 0, crusader, ticks );
	CHECK( about( n / ticks, ROLL_OUT, 0.05f ) );
	n = 0;
	for (float w = v; w > 0; ++n) w = GXDriveRule::speed( w, JUMP | AHEAD, crusader, ticks );
	CHECK( about( n / ticks, HARD_BRAKE, 0.05f ) );
	bool stood = false;
	for (int i = 0; i < 3 * second; ++i) { v = GXDriveRule::speed( v, BACK, crusader, ticks ); stood = stood || v == 0; }
	CHECK( stood && about( v, -crusader.speed * BACK_SPEED ) );
	CHECK( GXDriveRule::speed( 0, AHEAD | BACK, crusader, ticks ) == 0 );

	// the heavy one takes longer, but nobody longer than SLOWEST
	n = 0;
	for (v = 0; v < overlord.speed; ++n) v = GXDriveRule::speed( v, AHEAD, overlord, ticks );
	CHECK( about( n / ticks, 20.0f / 15, 0.05f ) );
	const Tank lame = { 1, 0, 0, 0, false }, rocket = { 1, 1000, 0, 0, false };
	n = 0;
	for (v = 0; v < 1 && n < 10000; ++n) v = GXDriveRule::speed( v, AHEAD, lame, ticks );
	CHECK( about( n / ticks, SLOWEST, 0.05f ) );
	CHECK( GXDriveRule::speed( 0, AHEAD, rocket, ticks ) < 1 );

	// wounded in full drive: slower, not at once
	const Tank hurt = { 20 / ticks, 90 / ticks / ticks, 1000, HALF_TURN / ticks, false };
	v = GXDriveRule::speed( crusader.speed, AHEAD, hurt, ticks );
	CHECK( v < crusader.speed && v > hurt.speed );

	// a stop cut off: nothing turns that cannot move
	const Tank broken = { 0, 0, 0, 0.1f, false };
	CHECK( GXDriveRule::speed( 0, AHEAD, broken, ticks ) == 0 && mostTurn( 0, broken ) == 0 );

	// turning: tracks on the spot, left is +, less at speed; wheels only when they roll, the other way round in reverse
	float w = 0;
	for (int i = 0; i < second; ++i) w = GXDriveRule::turn( w, 0, LEFT, crusader, ticks );
	CHECK( w == crusader.turn );
	CHECK( GXDriveRule::turn( 0, 0, LEFT, crusader, ticks ) < crusader.turn / 4 );
	CHECK( about( mostTurn( crusader.speed, crusader ), crusader.turn * TURN_AT_SPEED ) );
	w = GXDriveRule::turn( w, crusader.speed, LEFT, crusader, ticks );
	CHECK( w <= mostTurn( crusader.speed, crusader ) );
	for (int i = 0; i < second; ++i) w = GXDriveRule::turn( w, 0, 0, crusader, ticks );
	CHECK( w == 0 && GXDriveRule::turn( 0, 0, LEFT | RIGHT, crusader, ticks ) == 0 );
	CHECK( GXDriveRule::turn( 0, 0, LEFT, humvee, ticks ) == 0 );
	CHECK( GXDriveRule::turn( 0, humvee.speed, LEFT, humvee, ticks ) > 0 );
	CHECK( GXDriveRule::turn( 0, -humvee.speed / 2, LEFT, humvee, ticks ) < 0 );
	CHECK( GXDriveRule::turn( 0, -crusader.speed / 2, LEFT, crusader, ticks ) > 0 );

	// to an angle: it gets there from both sides and does not swing past it
	for (const Tank &t : { crusader, overlord })
		for (const float start : { 3.0f, 0.5f, 0.02f, -0.02f, -1.0f, -3.0f })
		{
			float off = start, turning = 0, past = 0;
			for (int i = 0; i < 6 * second; ++i)
			{
				turning = turnTo( turning, 0, off, t, ticks );
				off -= turning;
				if (off * start < 0 && std::fabs( off ) > past) past = std::fabs( off );
			}
			CHECK( std::fabs( off ) < 0.005f && past < 0.02f );
		}
}

int main()
{
	drives( 60 );
	drives( 30 );

	// where it may stand
	CHECK( fits( 0, 0, false, false ) && !fits( 0, 1, false, false ) && !fits( 0, 3, false, true ) );
	CHECK( fits( 3, 3, false, false ) && fits( 3, 0, false, false ) && !fits( 3, 6, false, false ) );
	CHECK( !fits( 3, 3, false, true ) );			// not through a thin wall it leans on
	CHECK( fits( 9, 9, true, true ) );				// out of a factory's door

	// the width of Pathfinder::getRadiusAndCenter
	struct { float radius; int low, high; bool middle; } sizes[] = {
		{ 3, 0, 0, true }, { 8, -1, 0, false }, { 12, -1, 0, false }, { 18, -1, 1, true }, { 20, -2, 1, false }, { 26, -2, 2, true },
		{ 33, -2, 2, true }, { 60, -2, 2, true } };
	for (const auto &s : sizes)
	{
		int low = 9, high = 9;
		bool middle = false;
		width( s.radius, 10, low, high, middle );
		if (low != s.low || high != s.high || middle != s.middle)
		{
			++s_failed;
			std::printf( "width of %.0f: %d..%d %d\n", s.radius, low, high, middle ? 1 : 0 );
		}
	}

	CHECK( onTarget( 0.04f, 0 ) && !onTarget( -0.06f, 0 ) && onTarget( -0.3f, 0.35f ) );

	std::printf( s_failed == 0 ? "all fine\n" : "%d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
