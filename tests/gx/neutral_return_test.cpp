// Host test for destroyed neutral buildings that come back. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\neutral_return_test.cpp && neutral_return_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXNeutralReturnRule.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXNeutralReturnRule;

int main()
{
	CHECK( mode( -4 ) == OFF && mode( 0 ) == OFF && mode( 1 ) == BUILDER && mode( 2 ) == TECH_ALONE && mode( 3 ) == ALL_ALONE && mode( 9 ) == ALL_ALONE );
	CHECK( price( true ) == 1500 && price( false ) == 500 );

	// who comes back by itself
	CHECK( !comesAlone( OFF, true, false ) && !comesAlone( BUILDER, true, false ) );
	CHECK( comesAlone( TECH_ALONE, true, false ) && !comesAlone( TECH_ALONE, false, false ) );
	CHECK( comesAlone( ALL_ALONE, true, false ) && comesAlone( ALL_ALONE, false, false ) );
	CHECK( !comesAlone( TECH_ALONE, true, true ) && !comesAlone( ALL_ALONE, true, true ) && !comesAlone( ALL_ALONE, false, true ) );

	// the same seconds at both step rates
	for( int hz = 30; hz <= 60; hz += 30 )
	{
		CHECK( buildFrames( true, hz ) == 30 * hz && buildFrames( false, hz ) == 15 * hz );
		CHECK( !passed( 1000 + 300 * hz - 1, 1000, RETURN_SECONDS, hz ) );
		CHECK( passed( 1000 + 300 * hz, 1000, RETURN_SECONDS, hz ) );
		CHECK( !passed( 999, 1000, 0, hz ) );		// not yet: a retry set for later
		CHECK( passed( 1000, 1000, 0, hz ) );
	}

	// see-through while it goes up, solid only when it is done
	CHECK( siteOpacity( -1.0f ) == siteOpacity( 0.0f ) && siteOpacity( 0.0f ) > 0.2f && siteOpacity( 0.0f ) < 0.4f );
	CHECK( siteOpacity( 50.0f ) > siteOpacity( 10.0f ) && siteOpacity( 99.9f ) < 0.9f && siteOpacity( 100.0f ) == 1.0f );

	// what is on the spot
	There unit, house, neighbour, ruin, enemy;
	house.fixed = neighbour.fixed = neighbour.before = true;
	ruin.nothing = ruin.fixed = true;
	enemy.enemy = true;
	CHECK( blocksReturn( unit ) && blocksReturn( enemy ) && blocksReturn( house ) && !blocksReturn( neighbour ) && !blocksReturn( ruin ) );
	CHECK( !blocksBuilder( unit ) && blocksBuilder( enemy ) && blocksBuilder( house ) && !blocksBuilder( neighbour ) && !blocksBuilder( ruin ) );
	CHECK( !newBuilding( unit ) && newBuilding( house ) && !newBuilding( neighbour ) && !newBuilding( ruin ) );
	unit.before = true;													// a tank that was beside it and rolled on
	CHECK( blocksReturn( unit ) );

	CHECK( sameSpot( 10.0f, 10.0f, 10.5f, 9.5f ) && !sameSpot( 10.0f, 10.0f, 12.0f, 10.0f ) );

	// the footprint: 40 long, 10 wide, then a quarter turn
	CHECK( inside( 39.0f, 9.0f, 0.0f, 40.0f, 10.0f ) && !inside( 9.0f, 39.0f, 0.0f, 40.0f, 10.0f ) );
	CHECK( !inside( 39.0f, 9.0f, 1.5707963f, 40.0f, 10.0f ) && inside( 9.0f, 39.0f, 1.5707963f, 40.0f, 10.0f ) );
	CHECK( inside( 28.0f, 28.0f, 0.785398f, 40.0f, 10.0f ) && !inside( 28.0f, -28.0f, 0.785398f, 40.0f, 10.0f ) );
	CHECK( inside( 0.0f, 19.0f, 0.3f, 20.0f, 0.0f ) && !inside( 15.0f, 15.0f, 0.3f, 20.0f, 0.0f ) );

	printf( s_failed == 0 ? "neutral_return_test: all OK\n" : "neutral_return_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
