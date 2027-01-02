// Host test for the rules of quick save and quick load. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\quick_save_test.cpp && quick_save_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXQuickSave.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXQuickSaveRule;

int main()
{
	// the first press only asks
	CHECK( !confirmed( false, 1000u, 0u ) );
	CHECK( !confirmed( false, 1000u, 1000u ) );
	// the second press within the time loads
	CHECK( confirmed( true, 1000u, 1000u ) );
	CHECK( confirmed( true, 1000u + CONFIRM_MS, 1000u ) );
	// too late: it asks again
	CHECK( !confirmed( true, 1001u + CONFIRM_MS, 1000u ) );
	// the computer's clock wrapped between the two presses
	CHECK( confirmed( true, 500u, 0xFFFFFF00u ) );
	CHECK( !confirmed( true, CONFIRM_MS, 0xFFFFFF00u ) );

	const LoadNow playing = { true, true, false, false };
	CHECK( canLoad( playing ) );
	LoadNow n = playing; n.inMatch = false;		CHECK( !canLoad( n ) );
	n = playing; n.alone = false;				CHECK( !canLoad( n ) );
	n = playing; n.menu = true;					CHECK( !canLoad( n ) );
	n = playing; n.movie = true;				CHECK( !canLoad( n ) );

	if( s_failed == 0 )
		printf( "quick_save_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
