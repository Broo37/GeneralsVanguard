// Host test for the rules of taking a rally point away. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\rally_remove_test.cpp && rally_remove_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXRallyRemove.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRallyRemove;

int main()
{
	// switch, network, own building, click to flag
	CHECK( clickRemoves( true, false, true, 0.0f, 0.0f ) );
	CHECK( clickRemoves( true, false, true, FLAG_REACH, 0.0f ) );
	CHECK( clickRemoves( true, false, true, -9.0f, 9.0f ) );
	CHECK( !clickRemoves( true, false, true, FLAG_REACH, 1.0f ) );			// beside the flag: the point moves
	CHECK( !clickRemoves( true, false, true, 0.0f, -300.0f ) );
	CHECK( !clickRemoves( false, false, true, 0.0f, 0.0f ) );			// switched off
	CHECK( !clickRemoves( true, true, true, 0.0f, 0.0f ) );				// a network match
	CHECK( !clickRemoves( true, false, false, 0.0f, 0.0f ) );			// not the player's own

	CHECK( orderRemoves( 3, REMOVE, false ) );
	CHECK( orderRemoves( 4, REMOVE, false ) );
	CHECK( !orderRemoves( 2, REMOVE, false ) );		// the retail order: building and spot
	CHECK( !orderRemoves( 3, 0, false ) );
	CHECK( !orderRemoves( 3, -REMOVE, false ) );
	CHECK( !orderRemoves( 3, REMOVE, true ) );		// never in a network match

	if( s_failed == 0 )
		printf( "rally_remove_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
