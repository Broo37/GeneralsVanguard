// Host test for the rules of the low-supply warning. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\supply_warn_test.cpp && supply_warn_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXSupplyWarn.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXSupplyWarnRule;

int main()
{
	CHECK( stateOf( 30000 ) == FINE );
	CHECK( stateOf( LOW_MONEY + 1 ) == FINE );
	CHECK( stateOf( LOW_MONEY ) == LOW );
	CHECK( stateOf( 100 ) == LOW );
	CHECK( stateOf( 0 ) == EMPTY );
	CHECK( stateOf( -5 ) == EMPTY );

	// each thing is said once
	CHECK( say( FINE, FINE ) == NOTHING );
	CHECK( say( FINE, LOW ) == SAY_LOW );
	CHECK( say( LOW, LOW ) == NOTHING );
	CHECK( say( LOW, EMPTY ) == SAY_EMPTY );
	CHECK( say( EMPTY, EMPTY ) == NOTHING );
	CHECK( say( FINE, EMPTY ) == SAY_EMPTY );		// emptied between two looks
	// a pile that fills up again (a map that refills it) is quiet on the way up, and told of anew on the way down
	CHECK( say( EMPTY, LOW ) == NOTHING );
	CHECK( say( EMPTY, FINE ) == NOTHING );
	CHECK( say( LOW, FINE ) == NOTHING );

	// the game takes an empty pile off the map
	CHECK( gone( LOW ) == SAY_EMPTY );
	CHECK( gone( FINE ) == NOTHING );
	CHECK( gone( EMPTY ) == NOTHING );

	CHECK( inReach( 0.0f, 0.0f ) );
	CHECK( inReach( REACH, 0.0f ) );
	CHECK( inReach( -300.0f, 300.0f ) );
	CHECK( !inReach( REACH, 1.0f ) );
	CHECK( !inReach( 0.0f, -2000.0f ) );

	CHECK( !due( 100u, 100u, 30 ) );
	CHECK( !due( 159u, 100u, 30 ) );
	CHECK( due( 160u, 100u, 30 ) );
	CHECK( due( 5u, 100u, 30 ) );		// another match

	if( s_failed == 0 )
		printf( "supply_warn_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
