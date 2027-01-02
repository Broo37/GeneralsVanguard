// Host test for neutral buildings that repair themselves. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\neutral_mend_test.cpp && neutral_mend_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXNeutralMendRule.h"

#include <cmath>
#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXNeutralMendRule;

/// Seconds from a hit in frame `hitAt` until `health` is back to `goal` of `most`, asked once a second as the game does.
static int seconds( float health, float goal, float most, unsigned hitAt, unsigned perSecond )
{
	for( unsigned now = 0; now < 1000 * perSecond; now += perSecond )
	{
		if( now >= hitAt && quiet( now, true, hitAt, perSecond ) )
			health += amount( health, most );
		if( health >= goal )
			return (int)( now / perSecond );
	}
	return -1;
}

int main()
{
	for( unsigned hz = 30; hz <= 60; hz += 30 )
	{
		CHECK( quiet( 5, false, 0, hz ) );											// never hit: damaged since the map began
		CHECK( !quiet( 100, true, 100, hz ) );
		CHECK( !quiet( 100 + 10 * hz - 1, true, 100, hz ) );
		CHECK( quiet( 100 + 10 * hz, true, 100, hz ) );
	}
	CHECK( amount( 1000.0f, 1000.0f ) == 0.0f );
	CHECK( amount( 0.0f, 1000.0f ) == 0.0f );									// a ruin stays a ruin
	CHECK( amount( 0.0f, 0.0f ) == 0.0f );
	CHECK( std::fabs( amount( 500.0f, 1000.0f ) - 10.0f ) < 0.001f );

	// half of its health: 10 s quiet, then 50 s, alike at both step rates
	const int slow = seconds( 500.0f, 999.9f, 1000.0f, 0, 30 ), fast = seconds( 500.0f, 999.9f, 1000.0f, 0, 60 );
	CHECK( slow == fast );
	CHECK( slow >= 59 && slow <= 60 );

	printf( s_failed == 0 ? "neutral_mend_test: all OK\n" : "neutral_mend_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
