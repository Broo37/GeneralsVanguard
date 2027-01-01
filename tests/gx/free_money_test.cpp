// Host test for unlimited money. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\free_money_test.cpp && free_money_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXFreeMoney.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXFreeMoney;

	// the line's number
	CHECK( modeOf( 0 ) == OFF );
	CHECK( modeOf( 1 ) == YOURS );
	CHECK( modeOf( 2 ) == EVERYBODY );
	CHECK( modeOf( 3 ) == OFF );
	CHECK( modeOf( -1 ) == OFF );

	// whose money
	CHECK( !applies( OFF, true, false, false ) );
	CHECK( !applies( OFF, false, true, false ) );
	CHECK( applies( YOURS, true, false, false ) );
	CHECK( !applies( YOURS, false, true, false ) );		// "yours" leaves the computer players as they are
	CHECK( applies( EVERYBODY, true, false, false ) );
	CHECK( applies( EVERYBODY, false, true, false ) );
	CHECK( !applies( EVERYBODY, false, false, false ) );	// neither a person nor a computer player
	CHECK( !applies( YOURS, true, false, true ) );		// never in a network match
	CHECK( !applies( EVERYBODY, false, true, true ) );

	// the purse
	CHECK( toppedUp( 0 ) == FLOOR );
	CHECK( toppedUp( FLOOR - 1 ) == FLOOR );
	CHECK( toppedUp( FLOOR ) == FLOOR );
	CHECK( toppedUp( FLOOR + 700 ) == FLOOR + 700 );	// never lowered
	CHECK( FLOOR >= 20000 );

	if (s_failed == 0)
		printf( "free_money_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
