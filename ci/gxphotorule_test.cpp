// Checks of GameClient/GXPhotoRule.h on its own (test-photo-rule.yml). Not part of Generals Vanguard.

#include "GameClient/GXPhotoRule.h"

#include <cstdio>

using namespace GXPhotoRule;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static bool about( float a, float b, float slack = 0.001f ) { return std::fabs( a - b ) <= slack; }
static Pose at( float heading, float tilt ) { Pose p = { 100.0f, 200.0f, 50.0f, heading, tilt, 0.87f }; return p; }

int main()
{
	// looking along a direction and asking for it back
	for (float h = -3.0f; h <= 3.0f; h += 0.5f)
		for (float t = -1.5f; t <= 1.5f; t += 0.5f)
		{
			float f[3];
			forwardOf( at( h, t ), f );
			CHECK( about( f[0] * f[0] + f[1] * f[1] + f[2] * f[2], 1.0f ) );
			Pose q = at( 0.0f, 0.0f );
			lookAlong( q, f[0], f[1], f[2] );
			CHECK( about( q.heading, h, 0.01f ) && about( q.tilt, t, 0.01f ) );
		}
	{ Pose q = at( 0, 0 ); lookAlong( q, 0.0f, 0.0f, -1.0001f ); CHECK( q.tilt == -STEEPEST ); }

	// the mouse: right turns right (heading down), down looks down, never over the top
	{ Pose p = at( 0, 0 ); turn( p, 100, 0, 0.87f ); CHECK( about( p.heading, -0.25f ) && p.tilt == 0.0f ); }
	{ Pose p = at( 0, 0 ); turn( p, 0, 100, 0.87f ); CHECK( about( p.tilt, -0.25f ) ); }
	{ Pose p = at( 0, 0 ); turn( p, 0, 100000, 0.87f ); CHECK( p.tilt == -STEEPEST ); turn( p, 0, -200000, 0.87f ); CHECK( p.tilt == STEEPEST ); }
	{ Pose p = at( 3.1f, 0 ); turn( p, -100, 0, 0.87f ); CHECK( p.heading < 0.0f && p.heading >= -HALF_TURN ); }
	{ Pose p = at( 0, 0 ); p.lens = 0.435f; turn( p, 100, 0, 0.87f ); CHECK( about( p.heading, -0.125f ) ); }	// half the lens, half the turn
	{ Pose p = at( 0, 0 ); turn( p, 100, 0, 0.0f ); CHECK( about( p.heading, -0.25f ) ); }

	// the wheel
	{ Pose p = at( 0, 0 ); zoom( p, 1 ); CHECK( about( p.lens, 0.783f ) ); zoom( p, -1 ); CHECK( about( p.lens, 0.87f ) ); }
	{ Pose p = at( 0, 0 ); zoom( p, 500 ); CHECK( p.lens == LENS_LONG ); zoom( p, -500 ); CHECK( p.lens == LENS_WIDE ); }

	// flying: each direction, the same distance whatever is held
	{ Pose p = at( 0, 0 ); fly( p, 1, 0, 0, 10 ); CHECK( about( p.x, 110 ) && about( p.y, 200 ) && about( p.z, 50 ) ); }
	{ Pose p = at( 0, 0 ); fly( p, 0, 1, 0, 10 ); CHECK( about( p.x, 100 ) && about( p.y, 190 ) ); }			// looking along +x, right is -y
	{ Pose p = at( HALF_TURN / 2, 0 ); fly( p, 0, 1, 0, 10 ); CHECK( about( p.x, 110 ) && about( p.y, 200 ) ); }
	{ Pose p = at( 0, -1.0f ); fly( p, 0, 0, 1, 10 ); CHECK( about( p.z, 60 ) && about( p.x, 100 ) ); }		// up is the sky, not the top of the picture
	{ Pose p = at( 0, -1.0f ); fly( p, 1, 0, 0, 10 ); CHECK( p.z < 50 && p.x > 100 ); }
	{ Pose p = at( 0.7f, -0.4f ); fly( p, 1, 1, 1, 10 ); const float dx = p.x - 100, dy = p.y - 200, dz = p.z - 50; CHECK( about( std::sqrt( dx * dx + dy * dy + dz * dz ), 10, 0.01f ) ); }
	{ Pose p = at( 0.7f, -0.4f ); fly( p, 0, 0, 0, 10 ); CHECK( p.x == 100 && p.y == 200 && p.z == 50 ); }
	{ Pose p = at( 0, STEEPEST ); fly( p, 1, 0, -1, 10 ); CHECK( p.x == p.x && p.z == p.z ); }							// nearly cancels out: no nan

	// speed and time
	CHECK( speedAt( 0, false, false ) == 60 && speedAt( 5000, false, false ) == 800 );
	CHECK( speedAt( 300, true, false ) > speedAt( 300, false, false ) && speedAt( 300, false, true ) < speedAt( 300, false, false ) );
	CHECK( stepSeconds( -1 ) == 0 && about( stepSeconds( 0.016 ), 0.016f ) && about( stepSeconds( 5 ), 0.1f ) );

	// the ground, the sky, the edge
	{ Pose p = at( 0, 0 ); p.z = -40; keepOver( p, 20 ); CHECK( p.z == 26 ); p.z = 90000; keepOver( p, 20 ); CHECK( p.z == 3020 ); }
	{ Pose p = at( 0, 0 ); p.x = -5000; p.y = 9000; keepNear( p, 0, 0, 2000, 3000 ); CHECK( p.x == -600 && p.y == 3600 ); }

	// what is drawn
	CHECK( nearPlane( 6 ) >= 2 && nearPlane( 6 ) < 6 && nearPlane( 500 ) == 10 );
	{ Pose p = at( 0, 0 ); p.x = 0; p.y = 0; p.z = 0; CHECK( about( farthest( p, 0, 0, 300, 400, 0 ), 500 ) ); p.x = 300; p.y = 400; CHECK( about( farthest( p, 0, 0, 300, 400, 0 ), 500 ) ); }

	std::printf( s_failed ? "%d FAILED\n" : "all passed\n", s_failed );
	return s_failed ? 1 : 0;
}
