// Checks of GameClient/GXEyesRule.h on its own (test-eyes-rule.yml). Not part of Generals Vanguard.

#include "GameClient/GXEyesRule.h"

#include <cstdio>

using namespace GXEyesRule;
using GXPhotoRule::Pose;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static bool about( float a, float b, float slack = 0.001f ) { return std::fabs( a - b ) <= slack; }
static Pose at( float heading, float tilt ) { Pose p = { 0.0f, 0.0f, 0.0f, heading, tilt, LENS }; return p; }

int main()
{
	// the wheel: in the eyes, one notch out is a real step, all the way back in ends in the eyes again
	CHECK( stepBack( 0, 0 ) == 0 && stepBack( 0, 1 ) == 0 && stepBack( 0, -1 ) == FIRST_STEP_BACK );
	CHECK( about( stepBack( 0, -2 ), 50 ) && stepBack( 0, -100 ) == FARTHEST_BACK );
	{ float b = 0; for (int i = 0; i < 5; ++i) b = stepBack( b, -1 ); for (int i = 0; i < 5; ++i) b = stepBack( b, 1 ); CHECK( b == 0 ); }
	CHECK( stepBack( FARTHEST_BACK, 100 ) == 0 );

	// the unit turns: the picture comes along, what the mouse added stays, the short way round
	{
		Pose p = at( 1.0f, 0.2f );			// the player looks 0.5 to the left of the unit
		float followed = 0.5f;
		for (int i = 0; i < 300; ++i) turnAlong( p, followed, 2.0f, 1.0f / 60 );
		CHECK( about( followed, 2.0f ) && about( p.heading, 2.5f ) && p.tilt == 0.2f );
	}
	{
		Pose p = at( 3.0f, 0 );
		float followed = 3.0f;
		turnAlong( p, followed, -3.0f, 0.05f );			// 0.28 to the left over the half turn, not 6 to the right
		CHECK( about( p.heading, followed ) && ( p.heading > 3.0f || p.heading < -3.0f ) );
	}
	{ Pose p = at( 1, 0 ); float followed = 1; turnAlong( p, followed, 2, 0 ); CHECK( p.heading == 1 && followed == 1 ); }
	{	// the same at 30 and at 240 pictures a second
		Pose a = at( 0, 0 ), b = at( 0, 0 );
		float fa = 0, fb = 0;
		for (int i = 0; i < 6; ++i) turnAlong( a, fa, 1, 1.0f / 30 );
		for (int i = 0; i < 48; ++i) turnAlong( b, fb, 1, 1.0f / 240 );
		CHECK( about( a.heading, b.heading ) && a.heading > 0.5f && a.heading < 1.0f );
	}
	{ Pose p = at( 0, 1 ); float followed = 0; lookAhead( p, followed, 7.0f ); CHECK( about( p.heading, 7.0f - 2 * GXPhotoRule::HALF_TURN ) && followed == p.heading && p.tilt < 0 ); }

	// the seat
	{ Pose p = at( 0, 0 ); sit( p, 10, 20, 30, 0 ); CHECK( p.x == 10 && p.y == 20 && p.z == 30 ); }
	{ Pose p = at( 0, 0 ); sit( p, 10, 20, 30, 40 ); CHECK( about( p.x, -30 ) && about( p.y, 20 ) && about( p.z, 40 ) ); }
	CHECK( eyeHeight( 10, true, false ) < 10 && eyeHeight( 10, false, false ) > 10 );
	{	// one step behind an aircraft as tall as a Comanche: its middle is in the picture (25 degrees down at 16:10)
		const float up = eyeHeight( 25, false, true );
		Pose p = at( 0, 0 ); float followed = 0; lookAhead( p, followed, 0 ); sit( p, 0, 0, up, FIRST_STEP_BACK );
		CHECK( std::atan2( p.z - 12.5f, -p.x ) + p.tilt < 0.40f );
	}

	// the lens gets there and does not run past
	{ float l = LENS; for (int i = 0; i < 120; ++i) { ease( l, LENS_CLOSER, 1.0f / 60 ); CHECK( l >= LENS_CLOSER ); } CHECK( about( l, LENS_CLOSER ) ); }
	{ float l = LENS; ease( l, LENS_CLOSER, 0.1f ); CHECK( l < LENS && l > LENS_CLOSER ); }

	// something wide in front of the eyes: to both sides alike, one row is level, a barrel or two is not wide
	CHECK( about( wayTurn( 0 ), -wayTurn( WAY_COLUMNS - 1 ) ) && about( wayTurn( WAY_COLUMNS / 2 ), 0 ) );
	CHECK( wayTilt( 0 ) < wayTilt( 1 ) && about( wayTilt( 2 ), 0 ) && wayTilt( WAY_ROWS - 1 ) > 0 );
	CHECK( !wideInTheWay( 0 ) && !wideInTheWay( 3 ) && wideInTheWay( 4 ) && wideInTheWay( WAY_COLUMNS ) );
	{ float rise = 0; int steps = 0; while (riseOn( rise )) ++steps; CHECK( steps == 7 && about( rise, RISE_MOST ) && !riseOn( rise ) && about( rise, RISE_MOST ) ); }

	{	// down again only after the step below was clear for a while without a break, and never under the seat
		float rise = 4, clear = 0;
		for (int i = 0; i < 80; ++i) comeDown( rise, clear, false, 1.0f / 60 );
		CHECK( rise == 4 );
		comeDown( rise, clear, true, 1.0f / 60 );
		for (int i = 0; i < 80; ++i) comeDown( rise, clear, false, 1.0f / 60 );
		CHECK( rise == 4 );
		for (int i = 0; i < 20; ++i) comeDown( rise, clear, false, 1.0f / 60 );
		CHECK( rise == 2 );
		for (int i = 0; i < 600; ++i) comeDown( rise, clear, false, 1.0f / 60 );
		CHECK( rise == 0 && clear == 0 );
	}

	std::printf( s_failed ? "%d FAILED\n" : "all passed\n", s_failed );
	return s_failed ? 1 : 0;
}
