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
	// switch, network, ctrl, alt, shift, on itself, has a rally point
	CHECK( clickRemoves( true, false, true, false, false, true, true ) );
	CHECK( !clickRemoves( false, false, true, false, false, true, true ) );		// switched off
	CHECK( !clickRemoves( true, true, true, false, false, true, true ) );		// a network match
	CHECK( !clickRemoves( true, false, false, false, false, true, true ) );		// a plain click
	CHECK( !clickRemoves( true, false, true, true, false, true, true ) );		// Ctrl+Alt is another order
	CHECK( !clickRemoves( true, false, true, false, true, true, true ) );		// Ctrl+Shift too
	CHECK( !clickRemoves( true, false, true, false, false, false, true ) );		// on the ground or on another thing
	CHECK( !clickRemoves( true, false, true, false, false, true, false ) );		// nothing to take away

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
