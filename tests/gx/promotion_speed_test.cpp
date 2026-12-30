// Host test for the promotion speed rule. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\promotion_speed_test.cpp && promotion_speed_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXPromotionSpeed.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXPromotionSpeed;

	// what the file says, kept inside 50 to 500; 0 and below is the game as it was
	CHECK( percent( 100 ) == 100 );
	CHECK( percent( 0 ) == 100 );
	CHECK( percent( -20 ) == 100 );
	CHECK( percent( 10 ) == 50 );
	CHECK( percent( 50 ) == 50 );
	CHECK( percent( 150 ) == 150 );
	CHECK( percent( 9000 ) == 500 );

	// normal speed changes nothing, whatever the award
	CHECK( scaled( 7, 100 ) == 7 );
	CHECK( scaled( -30, 100 ) == -30 );

	// faster and slower, rounded up: one point stays a point
	CHECK( scaled( 40, 200 ) == 80 );
	CHECK( scaled( 40, 50 ) == 20 );
	CHECK( scaled( 5, 50 ) == 3 );
	CHECK( scaled( 1, 50 ) == 1 );
	CHECK( scaled( 5, 150 ) == 8 );
	CHECK( scaled( 1000, 500 ) == 5000 );

	// nothing earned stays nothing, a loss is never made bigger, a huge award does not wrap round
	CHECK( scaled( 0, 500 ) == 0 );
	CHECK( scaled( -30, 500 ) == -30 );
	CHECK( scaled( 400000000, 500 ) == 2000000000 );

	// a person outside network matches
	CHECK( counts( true, false ) );
	CHECK( !counts( false, false ) );
	CHECK( !counts( true, true ) );

	if( s_failed == 0 )
		printf( "promotion speed: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
