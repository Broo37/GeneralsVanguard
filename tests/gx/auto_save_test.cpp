// Host test for the rules of the automatic save. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\auto_save_test.cpp && auto_save_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXAutoSave.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXAutoSaveRule;

int main()
{
	CHECK( minutes( -3 ) == 0 );
	CHECK( minutes( 0 ) == 0 );
	CHECK( minutes( 5 ) == 5 );
	CHECK( minutes( 900 ) == MOST_MINUTES );

	const Now playing = { true, true, false, false, false, false, false };
	CHECK( canSave( playing ) );
	Now n = playing; n.inMatch = false;		CHECK( !canSave( n ) );
	n = playing; n.alone = false;			CHECK( !canSave( n ) );
	n = playing; n.paused = true;			CHECK( !canSave( n ) );
	n = playing; n.inputOff = true;			CHECK( !canSave( n ) );
	n = playing; n.letterbox = true;		CHECK( !canSave( n ) );
	n = playing; n.movie = true;			CHECK( !canSave( n ) );
	n = playing; n.ending = true;			CHECK( !canSave( n ) );

	CHECK( !due( 18000, 0, 0, 60 ) );			// off
	CHECK( !due( 17999, 0, 5, 60 ) );
	CHECK( due( 18000, 0, 5, 60 ) );
	CHECK( due( 9000, 0, 5, 30 ) );				// the 30-step game counts its own ticks
	CHECK( !due( 100, 90000, 5, 60 ) );			// another match's clock

	long long none[SLOTS] = { 0, 0, 0 };		CHECK( pickSlot( none ) == 0 );
	long long one[SLOTS] = { 50, 0, 0 };		CHECK( pickSlot( one ) == 1 );
	long long two[SLOTS] = { 50, 60, 0 };		CHECK( pickSlot( two ) == 2 );
	long long full[SLOTS] = { 50, 60, 70 };		CHECK( pickSlot( full ) == 0 );
	long long round[SLOTS] = { 80, 60, 70 };	CHECK( pickSlot( round ) == 1 );
	long long hole[SLOTS] = { 80, 90, 0 };		CHECK( pickSlot( hole ) == 2 );	// the player deleted one

	if (s_failed == 0)
		printf( "all checks passed\n" );
	return s_failed ? 1 : 0;
}
