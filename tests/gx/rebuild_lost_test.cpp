// Host test for the rules of "rebuild what I lost". No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\rebuild_lost_test.cpp && rebuild_lost_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXRebuildLost.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRebuildLost;

static Want want( int rank, unsigned serial, int cost )
{
	const Want w = { rank, serial, cost, true, false, false };
	return w;
}

int main()
{
	// what goes first
	CHECK( rankOf( true, true, false, false ) == R_POWER );			// power is low
	CHECK( rankOf( true, false, false, false ) == R_REST );			// power is fine: a power plant is one of the rest
	CHECK( rankOf( false, true, true, false ) == R_BUILDERS );
	CHECK( rankOf( false, true, false, true ) == R_DEFENCE );
	CHECK( rankOf( false, false, false, false ) == R_REST );
	CHECK( R_POWER < R_BUILDERS && R_BUILDERS < R_DEFENCE && R_DEFENCE < R_REST );

	// the line: by rank, then the one lost first; what cannot be built now or is in danger has no place in it
	Want w[5] = { want( R_REST, 1, 600 ), want( R_DEFENCE, 3, 1000 ), want( R_DEFENCE, 2, 1000 ), want( R_POWER, 4, 700 ), want( R_DEFENCE, 5, 1000 ) };
	w[4].danger = true;
	int line[5];
	CHECK( lineUp( w, 5, line ) == 4 );
	CHECK( line[0] == 3 && line[1] == 2 && line[2] == 1 && line[3] == 0 );
	w[3].can = false;
	CHECK( lineUp( w, 5, line ) == 3 && line[0] == 2 );
	w[2].taken = true;			// a builder is on its way there
	CHECK( lineUp( w, 5, line ) == 2 && line[0] == 1 && line[1] == 0 );
	CHECK( lineUp( w, 0, line ) == 0 );

	// the money: the first in line waits for its own, a cheaper one behind it does not jump ahead
	CHECK( pays( 1000, 0, 1000 ) );
	CHECK( !pays( 999, 0, 1000 ) );
	CHECK( !pays( 1500, 700, 1000 ) );		// 700 belongs to the one a builder walks to
	CHECK( pays( 0, 0, 0 ) );

	// a spot rests after a loss, longer each time it is lost again
	CHECK( restSeconds( 0 ) == 8 );
	CHECK( restSeconds( 1 ) == 30 );
	CHECK( restSeconds( 2 ) == 60 );
	CHECK( restSeconds( 50 ) == 120 );

	// the same spot
	CHECK( sameSpot( 100.0f, 100.0f, 104.0f, 103.0f, 20.0f ) );
	CHECK( !sameSpot( 100.0f, 100.0f, 130.0f, 100.0f, 20.0f ) );

	// who may be sent
	CHECK( mayGo( true, false, false ) );						// stands idle
	CHECK( !mayGo( false, false, false ) );					// repairs, or walks where the player sent it
	CHECK( mayGo( false, true, false ) );						// gathers, and nobody is at work for the list yet
	CHECK( !mayGo( false, true, true ) );						// gathers on: one is already building

	// a far one stays where it is when a near one will be free soon
	CHECK( !betterWait( 700.0f, 50.0f ) );					// not far
	CHECK( betterWait( 1500.0f, 200.0f ) );
	CHECK( !betterWait( 1500.0f, 1000.0f ) );				// the busy one is not much nearer
	CHECK( !betterWait( 1500.0f, -1.0f ) );					// no busy one at all

	if (s_failed == 0)
		printf( "all checks passed\n" );
	return s_failed ? 1 : 0;
}
