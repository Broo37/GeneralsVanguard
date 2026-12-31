// Host test for the skidding planes. No engine needed:
//   cl /std:c++17 /EHsc /nologo /W4 /I Core\GameEngine\Include tests\gx\plane_skid_test.cpp && plane_skid_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXPlaneSkid.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXPlaneSkid;

static bool near( float a, float b, float off = 0.001f ) { return std::fabs( a - b ) <= off; }

int main()
{
	// too slow, or no speed at all: no slide, and it is over at once
	const float none[] = { 0.0f, -5.0f, SLOWEST - 0.1f, std::nanf( "" ) };
	for (float speed : none)
	{
		const Slide s = plan( speed, 1.0f, 0.2f, 7 );
		CHECK( s.seconds == 0.0f && s.speed == 0.0f && distance( s, 0.0f ) == 0.0f && distance( s, 1.0f ) == 0.0f );
		CHECK( done( s, 0.0f ) == 1.0f && strength( s, 0.0f ) == 0.0f );
	}

	// the angles it comes down with are the ones it starts with, whatever number of rolls it made in the air
	CHECK( near( wrapped( 7.0f * PI_F ), PI_F ) || near( wrapped( 7.0f * PI_F ), -PI_F ) );
	CHECK( near( plan( 100.0f, 4.0f * PI_F + 0.5f, 0.0f, 1 ).roll, 0.5f ) );

	int left = 0, right = 0;
	for (unsigned int id = 1; id <= 400; ++id)
	{
		for (float speed = SLOWEST; speed <= 400.0f; speed += 18.5f)
		{
			const float roll = wrapped( 0.37f * id ), pitch = 0.4f * std::sin( (float)id );
			const Slide s = plan( speed, roll, pitch, id );
			CHECK( s.seconds >= SHORTEST && s.seconds <= LONGEST );
			CHECK( s.speed <= FASTEST * KEPT && s.speed <= speed );
			CHECK( std::fabs( s.turn ) >= LEAST_TURN && std::fabs( s.turn ) <= MOST_TURN );
			CHECK( s.level < s.seconds + 0.06f );												// it lies flat before it breaks up
			CHECK( near( rollAt( s, 0.0f ), roll ) && near( pitchAt( s, 0.0f ), pitch ) && turnAt( s, 0.0f ) == 0.0f );
			CHECK( near( std::fabs( rollAt( s, s.seconds + 0.1f ) ), WING_DRAGS ) && pitchAt( s, s.seconds + 0.1f ) == 0.0f );
			CHECK( near( distance( s, 99.0f ), 0.5f * s.speed * s.seconds ) && distance( s, 99.0f ) <= 128.0f );

			// 60 steps a second: always forward, never faster than when it came down, slower every step
			float before = 0.0f, stepBefore = 1e9f;
			for (int i = 1; i <= 130; ++i)
			{
				const float at = distance( s, i / 60.0f ), step = at - before;
				CHECK( step >= 0.0f && step <= s.speed / 60.0f + 0.01f && step <= stepBefore + 0.001f );
				before = at;
				stepBefore = step;
			}
		}
		(plan( 100.0f, 0.0f, 0.0f, id ).turn > 0.0f ? left : right)++;
	}
	CHECK( left > 120 && right > 120 );		// not all planes swing the same way

	// 30 steps and 60 steps a second give the same slide
	const Slide s = plan( 120.0f, 2.0f, 0.1f, 42 );
	for (int i = 0; i < 60; ++i)
		CHECK( distance( s, i / 30.0f ) == distance( s, (2 * i) / 60.0f ) );

	printf( s_failed ? "%d checks FAILED\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}