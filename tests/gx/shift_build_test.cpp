// Host test for the switch that brings both Shift rules to every solo game. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\shift_build_test.cpp && shift_build_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXShiftBuild.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXShiftBuild;
	using namespace GXProRules;

	// the switch: only in a solo game
	CHECK( added( true, false ) == RULES );
	CHECK( added( false, false ) == 0 );
	CHECK( added( true, true ) == 0 );
	CHECK( added( false, true ) == 0 );

	// both Shift rules and not one of the bans
	for( int i = 0; i < GXProRules::COUNT; ++i )
	{
		const unsigned bit = 1u << i;
		const bool shift = bit == SHIFT_PRODUCTION_QUEUE || bit == SHIFT_PLACE_BUILDINGS;
		CHECK( inForce( 0, added( true, false ), bit ) == shift );
		CHECK( !inForce( 0, added( false, false ), bit ) );
		// what the match itself has stays, switch or not
		CHECK( inForce( bit, added( false, false ), bit ) );
		CHECK( inForce( bit, added( true, true ), bit ) );
		CHECK( inForce( NO_AURORA, added( true, false ), bit ) == ( shift || bit == NO_AURORA ) );
	}

	// a click is worth what the rule says
	CHECK( buildBatch( 0 | added( true, false ), true, false ) == SHIFT_BATCH );
	CHECK( buildBatch( 0 | added( true, false ), false, true ) == CTRL_BATCH );
	CHECK( buildBatch( 0 | added( true, false ), true, true ) == CTRL_SHIFT_BATCH );
	CHECK( buildBatch( 0 | added( true, false ), false, false ) == 1 );
	CHECK( buildBatch( 0 | added( false, false ), true, true ) == 1 );
	CHECK( buildBatch( 0 | added( true, true ), true, true ) == 1 );

	// a site that waits its turn: every condition is needed
	CHECK( waits( true, true, false, true, true ) );
	CHECK( !waits( false, true, false, true, true ) );
	CHECK( !waits( true, false, false, true, true ) );	// finished
	CHECK( !waits( true, true, true, true, true ) );		// somebody builds it, or gave it up
	CHECK( !waits( true, true, false, false, true ) );	// its builder is dead
	CHECK( !waits( true, true, false, true, false ) );	// captured

	// Shift let go: the building leaves the cursor, but a click that has begun still counts
	CHECK( placingEnds( true, false, false ) );
	CHECK( !placingEnds( true, true, false ) );
	CHECK( !placingEnds( true, false, true ) );
	CHECK( !placingEnds( false, false, false ) );

	if( s_failed == 0 )
		printf( "shift_build_test: all passed\n" );
	return s_failed == 0 ? 0 : 1;
}
