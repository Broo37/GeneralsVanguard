// Checks of GameLogic/GXFootRule.h on its own (test-foot-rule.yml). Not part of Generals Vanguard.

#include "GameLogic/GXFootRule.h"

#include <cstdio>

using namespace GXFootRule;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static bool about( float a, float b, float slack = 0.01f ) { return std::fabs( a - b ) <= slack; }

int main()
{
	// where the keys lead: heading 0 looks along +x, left is +y
	{ const Way w = way( ON | AHEAD, 0, 1 ); CHECK( w.x == 1 && w.y == 0 ); }
	{ const Way w = way( ON | LEFT, 0, 1 ); CHECK( about( w.x, 0 ) && w.y == 1 ); }
	{ const Way w = way( ON | RIGHT, 1, 0 ); CHECK( w.x == 1 && about( w.y, 0 ) ); }		// looking along +y, right is +x
	{ const Way w = way( ON | AHEAD | RIGHT, 0, 1 ); CHECK( about( w.x * w.x + w.y * w.y, 1 ) && w.x > 0 && w.y < 0 ); }
	{ const Way w = way( ON | AHEAD | BACK | LEFT | RIGHT, 0.6f, 0.8f ); CHECK( w.x == 0 && w.y == 0 ); }

	// running: only ahead
	CHECK( speed( AHEAD, 20 ) == 20 && speed( AHEAD | RUN, 20 ) == 30 && speed( BACK | RUN, 20 ) == 20 && speed( LEFT | RUN, 20 ) == 20 );

	// the own speed after a tenth of a second, never more, and a stop as quick
	{
		float vx = 0, vy = 0;
		const Way go = { 1, 0 }, stop = { 0, 0 };
		for (int i = 0; i < STEPS_A_SECOND / 10; ++i) speedUp( vx, vy, go, 20, 20, false );
		CHECK( about( vx, 20 ) && vy == 0 );
		for (int i = 0; i < 100; ++i) speedUp( vx, vy, go, 20, 20, false );
		CHECK( about( vx, 20 ) );
		for (int i = 0; i < STEPS_A_SECOND / 10; ++i) speedUp( vx, vy, stop, 0, 20, false );
		CHECK( about( vx, 0 ) );
		speedUp( vx, vy, go, 20, 20, true );
		CHECK( vx > 0 && vx < 0.5f );			// in the air there is little to push against
	}

	// a jump gets as high as it should and lands
	{
		float vz = jumpSpeed(), feet = 100, top = 0;
		int steps = 0;
		for (; steps < 1000; ++steps)
		{
			const float air = fall( feet, 100, vz );
			feet = 100 + air;
			top = air > top ? air : top;
			if (air == 0) break;
		}
		CHECK( about( top, JUMP_HEIGHT, 0.1f ) && vz == 0 && feet == 100 );
		CHECK( steps > STEPS_A_SECOND / 2 && steps < STEPS_A_SECOND );
	}
	{ float vz = 0; CHECK( fall( 110, 100, vz ) > 9.9f && vz < 0 ); }		// off an edge: it falls, it is not put down

	// steps and slopes
	CHECK( canStep( 2.9f, 1 ) && !canStep( 3.1f, 1 ) && !canStep( 0.5f, 0.5f ) && canStep( -5, 0.5f ) && canStep( 0, 0.1f ) );

	// along a wall: a wall across x stops only x
	{
		float vx = 10, vy = 10, y = 0;
		slide( vx, vy, [&]( float dx, float dy ) { if (dx != 0) return false; y += dy; return true; } );
		CHECK( vx == 0 && vy == 10 && y > 0 );
	}

	// over a wall: up before across, down after, both ends on the ground
	{
		float across, up;
		climb( 0, 8, across, up );		CHECK( across == 0 && up == 0 );
		climb( 0.25f, 8, across, up );	CHECK( across == 0 && about( up, 8 ) );
		climb( 0.5f, 8, across, up );	CHECK( about( across, 0.5f ) && about( up, 8 ) );
		climb( 0.75f, 8, across, up );	CHECK( about( across, 1 ) && about( up, 8 ) );
		climb( 1, 8, across, up );		CHECK( across == 1 && about( up, 0 ) );
	}

	// a shot at a far hill lands at the end of the weapon's reach, one in reach stays
	{
		float x = 1000, y = 10;
		CHECK( reach( 0, 10, 100, x, y ) && about( x, 95 ) && about( y, 10 ) );
		x = 50; y = 50;
		CHECK( !reach( 0, 0, 100, x, y ) && x == 50 && y == 50 );
		x = 0; y = 0;
		CHECK( !reach( 0, 0, 0, x, y ) );		// no reach and no way: nothing is divided by 0
	}

	if (s_failed == 0)
		std::printf( "all right\n" );
	return s_failed == 0 ? 0 : 1;
}
