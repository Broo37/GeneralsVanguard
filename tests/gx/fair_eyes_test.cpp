// Host test for fair eyes (enemy units only pick targets their own side can see). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\fair_eyes_test.cpp && fair_eyes_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXFairEyes.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXFairEyes;

	// whose units: every condition is needed
	CHECK( applies( true, true, true, false ) );
	CHECK( !applies( false, true, true, false ) );	// switched off
	CHECK( !applies( true, false, true, false ) );	// a person's units: the game asks the fog for them already
	CHECK( !applies( true, true, false, false ) );	// a computer player on the person's side
	CHECK( !applies( true, true, true, true ) );	// a network match

	// who hit me: ten seconds, at 30 and at 60 steps a second
	CHECK( remembersHit( 1000, 1000, 30 ) );
	CHECK( remembersHit( 1000, 1300, 30 ) );
	CHECK( !remembersHit( 1000, 1301, 30 ) );
	CHECK( remembersHit( 1000, 1600, 60 ) );
	CHECK( !remembersHit( 1000, 1601, 60 ) );
	CHECK( !remembersHit( NEVER, 5, 30 ) );			// never hit
	CHECK( !remembersHit( NEVER, NEVER, 30 ) );
	CHECK( !remembersHit( 2000, 1000, 30 ) );		// a frame that is still to come

	CHECK( mayPick( true, false ) );
	CHECK( mayPick( false, true ) );
	CHECK( !mayPick( false, false ) );

	if( s_failed == 0 )
		printf( "fair_eyes_test: all passed\n" );
	return s_failed == 0 ? 0 : 1;
}
