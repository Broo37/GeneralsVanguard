// Host test for the escort rule (guards of a moving unit stay beside it). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\escort_test.cpp && escort_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXEscort.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static float dist( float ax, float ay, float bx, float by )
{
	return sqrtf( (ax - bx) * (ax - bx) + (ay - by) * (ay - by) );
}
static bool near1( float a, float b ) { return fabsf( a - b ) < 0.5f; }

/// A guard on open ground behind the rule for some seconds: the furthest it gets from a tank driving at tankSpeed,
/// after the first `settle` seconds. It takes a new spot twice a second, as in the game.
static float furthest( float startX, float startY, float tankSpeed, float guardSpeed, float seconds, float settle )
{
	const float step = 1.0f / 30.0f;
	float gx = startX, gy = startY, ux = 0.0f, worst = 0.0f;
	GXEscort::Spot s;
	for( int i = 0; i * step < seconds; ++i )
	{
		if( i % 15 == 0 )
			s = GXEscort::spot( gx, gy, ux, 0.0f, tankSpeed, 0.0f, 20.0f );
		const float speed = s.beside && tankSpeed < guardSpeed ? tankSpeed : guardSpeed;
		const float left = dist( gx, gy, s.x, s.y );
		const float go = speed * step < left ? speed * step : left;
		if( left > 0.001f )
		{
			gx += (s.x - gx) * go / left;
			gy += (s.y - gy) * go / left;
		}
		ux += tankSpeed * step;
		if( i * step > settle && dist( gx, gy, ux, 0.0f ) > worst )
			worst = dist( gx, gy, ux, 0.0f );
	}
	return worst;
}

int main()
{
	using namespace GXEscort;

	// whose guards: every condition is needed
	CHECK( escorts( true, true, false, true, false ) );
	CHECK( !escorts( false, true, false, true, false ) );	// switched off
	CHECK( !escorts( true, false, false, true, false ) );	// a computer player's
	CHECK( !escorts( true, true, true, true, false ) );	// a network match
	CHECK( !escorts( true, true, false, false, false ) );	// guarding a building
	CHECK( !escorts( true, true, false, true, true ) );	// a jet

	// a standing unit: a guard beside it stays where it is, one far away comes to the near side, one too close makes room
	Spot s = spot( 80.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f );
	CHECK( near1( s.x, 80.0f ) && near1( s.y, 0.0f ) && s.beside );
	s = spot( 0.0f, 500.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f );
	CHECK( near1( s.x, 0.0f ) && near1( s.y, 20.0f + REACH ) && !s.beside );
	s = spot( 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f );
	CHECK( near1( s.x, 20.0f + ROOM ) && s.beside );

	// a driving unit: the same side, a little ahead
	s = spot( 0.0f, 80.0f, 0.0f, 0.0f, 40.0f, 0.0f, 20.0f );
	CHECK( near1( s.x, 40.0f * LEAD_SECONDS ) && near1( s.y, 80.0f ) );

	// exactly on top of it: a real spot, to the side of the way it drives, also when it stands
	s = spot( 0.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f, 20.0f );
	CHECK( near1( s.x, 40.0f * LEAD_SECONDS ) && near1( s.y, 20.0f + ROOM ) );
	s = spot( 5.0f, 5.0f, 5.0f, 5.0f, 0.0f, 0.0f, 20.0f );
	CHECK( near1( dist( s.x, s.y, 5.0f, 5.0f ), 20.0f + ROOM ) );

	// standing is standing: the tremble of a parked unit gives no lead
	CHECK( !moving( 1.0f ) && moving( 20.0f ) );

	// a whole drive of 40 seconds: beside it, behind it, and coming from far away
	CHECK( furthest( 0.0f, 60.0f, 30.0f, 40.0f, 40.0f, 1.0f ) <= 20.0f + REACH + SLACK );
	CHECK( furthest( -60.0f, 0.0f, 30.0f, 40.0f, 40.0f, 1.0f ) <= 20.0f + REACH + SLACK );
	CHECK( furthest( -300.0f, 0.0f, 30.0f, 60.0f, 40.0f, 15.0f ) <= 20.0f + REACH + SLACK );
	// a guard as fast as the unit itself does not fall behind
	CHECK( furthest( 0.0f, 60.0f, 30.0f, 30.0f, 40.0f, 1.0f ) <= 20.0f + REACH + SLACK );

	if( s_failed == 0 )
		printf( "escort: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
