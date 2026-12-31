// Host test for the rules of a firing spot (every vehicle of a group finds its own). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\all_fire_test.cpp && all_fire_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXAllFire.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXAllFire;

	// two tanks of three cells: 30 apart has room, the same spot and 20 have not
	CHECK( apart( 30, 0, 3, 3 ) );
	CHECK( apart( 21, 21, 3, 3 ) );
	CHECK( !apart( 0, 0, 3, 3 ) );
	CHECK( !apart( 20, 0, 3, 3 ) );
	CHECK( !apart( 30, 0, 5, 5 ) );		// bigger ones need more
	CHECK( apart( 50, 0, 5, 5 ) );

	// range 160, coming from the west: the limit is 128
	const float limit = nearest( 400, 160, false );
	CHECK( limit > 127.9f && limit < 128.1f );
	CHECK( !inTheFire( -160, 0, -400, 0, limit ) );
	CHECK( !inTheFire( -129, 0, -400, 0, limit ) );
	CHECK( inTheFire( -127, 0, -400, 0, limit ) );
	CHECK( inTheFire( 0, 0, -400, 0, limit ) );
	CHECK( !inTheFire( 0, 150, -400, 0, limit ) );		// to the side
	CHECK( !inTheFire( 0, -150, -400, 0, limit ) );
	CHECK( inTheFire( 150, 0, -400, 0, limit ) );		// behind it
	CHECK( inTheFire( 100, 110, -400, 0, limit ) );
	CHECK( inTheFire( -106, 0, -400, 0, nearest( 400, 150, false ) ) );		// where a friend's fuel-air rockets destroyed a tank

	// one that got its order nearer than that may go anywhere; one that was pushed in may not
	CHECK( nearest( 100, 160, false ) == 0.0f );
	CHECK( !inTheFire( 30, 0, -100, 0, nearest( 100, 160, false ) ) );
	CHECK( nearest( 100, 160, true ) == limit );
	CHECK( inTheFire( -90, 0, -100, 0, nearest( 100, 160, true ) ) );
	CHECK( !inTheFire( -140, 0, -100, 0, nearest( 100, 160, true ) ) );

	printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
