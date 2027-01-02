// Host test for what a selection box takes. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\army_box_test.cpp && army_box_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXArmyBox.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXArmyBox;

int main()
{
	CHECK( kindOf( true, false, false, false ) == WORKER );		// a dozer
	CHECK( kindOf( true, true, false, false ) == WORKER );		// a GLA worker
	CHECK( kindOf( false, true, false, false ) == WORKER );		// a supply truck, an empty Chinook
	CHECK( kindOf( false, true, true, false ) == ARMY );			// a Chinook with soldiers in it
	CHECK( kindOf( true, false, true, false ) == WORKER );		// a flying builder stays a builder
	CHECK( kindOf( false, false, false, false ) == ARMY );
	CHECK( kindOf( false, false, false, true ) == OTHER );		// a tank's drone

	CHECK( !workersLeave( {} ) );
	CHECK( !workersLeave( { WORKER, WORKER } ) );		// only workers: they are what the player wants
	CHECK( !workersLeave( { ARMY, ARMY } ) );
	CHECK( workersLeave( { WORKER, ARMY } ) );
	CHECK( !workersLeave( { WORKER, OTHER } ) );		// a drone or a building makes no army
	printf( s_failed == 0 ? "army_box_test: all OK\n" : "army_box_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
