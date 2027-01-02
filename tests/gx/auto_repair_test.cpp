// Host test for the rules of auto repair. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\auto_repair_test.cpp && auto_repair_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXAutoRepair.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXAutoRepairRule;

int main()
{
	CHECK( hurt( 50.0f, 100.0f ) );
	CHECK( hurt( 89.0f, 100.0f ) );
	CHECK( !hurt( 90.0f, 100.0f ) );				// a scratch
	CHECK( !hurt( 100.0f, 100.0f ) );
	CHECK( !hurt( 0.0f, 100.0f ) );					// dead
	CHECK( !hurt( 5.0f, 0.0f ) );

	CHECK( quiet( 1000, false, 0 ) );				// never hit
	CHECK( !quiet( 1000, true, 1000 ) );
	CHECK( !quiet( 1000, true, 1000 - QUIET_FRAMES + 1 ) );
	CHECK( quiet( 1000, true, 1000 - QUIET_FRAMES ) );
	CHECK( !quiet( 10, true, 20 ) );				// a stamp from the future: wait

	const Spot from = { 0.0f, 0.0f, 1 };
	const Spot targets[] = { { 300.0f, 0.0f, 10 }, { 100.0f, 0.0f, 11 }, { 0.0f, 650.0f, 12 }, { 800.0f, 0.0f, 13 } };
	CHECK( nearest( from, targets, 4, nullptr, 0, RANGE ) == 1 );
	const unsigned one[] = { 11 };
	CHECK( nearest( from, targets, 4, one, 1, RANGE ) == 0 );
	const unsigned two[] = { 11, 10 };
	CHECK( nearest( from, targets, 4, two, 2, RANGE ) == 2 );
	const unsigned three[] = { 11, 10, 12 };
	CHECK( nearest( from, targets, 4, three, 3, RANGE ) == -1 );		// 13 is out of range
	CHECK( nearest( from, targets, 0, nullptr, 0, RANGE ) == -1 );
	CHECK( nearest( from, targets, 4, nullptr, 0, 50.0f ) == -1 );
	CHECK( taken( 12, three, 3 ) && !taken( 13, three, 3 ) );

	if( s_failed == 0 )
		printf( "auto_repair_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
