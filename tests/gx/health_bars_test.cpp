// Host test for the rules of health bars on damaged units. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\health_bars_test.cpp && health_bars_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXHealthBars.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXHealthBarsRule;

int gxHealthBarsMode() { return MINE; }

int main()
{
	CHECK( mode( -3 ) == OFF && mode( 0 ) == OFF && mode( 1 ) == MINE && mode( 2 ) == EVERYONE && mode( 9 ) == EVERYONE );

	CHECK( !shows( OFF, true, true, 50.0f, 100.0f ) );
	CHECK( shows( MINE, true, true, 50.0f, 100.0f ) );
	CHECK( shows( MINE, true, true, 99.0f, 100.0f ) );
	CHECK( !shows( MINE, true, true, 100.0f, 100.0f ) );		// whole
	CHECK( !shows( MINE, true, true, 120.0f, 100.0f ) );
	CHECK( !shows( MINE, true, true, 0.0f, 100.0f ) );			// dead
	CHECK( !shows( MINE, true, true, 5.0f, 0.0f ) );
	CHECK( !shows( MINE, true, false, 50.0f, 100.0f ) );		// a mine, a shell
	CHECK( !shows( MINE, false, true, 50.0f, 100.0f ) );		// an enemy
	CHECK( shows( EVERYONE, false, true, 50.0f, 100.0f ) );
	CHECK( shows( EVERYONE, true, true, 50.0f, 100.0f ) );
	CHECK( !shows( EVERYONE, false, true, 100.0f, 100.0f ) );

	CHECK( leastWidth( 1600 ) == 40 && leastHeight( 1600 ) == 6 );
	CHECK( leastWidth( 1080 ) == 27 && leastHeight( 1080 ) == 4 );
	CHECK( leastWidth( 600 ) == 20 && leastHeight( 600 ) == 4 );

	if( s_failed == 0 )
		printf( "health_bars_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
