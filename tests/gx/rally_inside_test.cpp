// Host test for the rules of a rally point on a bunker, tunnel or transport. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\rally_inside_test.cpp && rally_inside_test.exe

typedef int Bool;
#include "Common/GXRallyInside.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRallyInside;

int main()
{
	CHECK( means( true, 0.0f, 0.0f ) );
	CHECK( means( true, 3.0f, -3.0f ) );
	CHECK( !means( true, 12.0f, 0.0f ) );			// the ground beside a small building
	CHECK( means( false, 0.0f, 0.0f ) );
	CHECK( !means( false, 1.0f, 0.0f ) );			// a transport that only parks at the rally point
	CHECK( !means( false, 0.0f, -40.0f ) );		// it drove off

	CHECK( arrived( 30.0f, 60.0f, 60.0f ) );
	CHECK( arrived( 30.0f, 180.0f, 0.0f ) );
	CHECK( !arrived( 30.0f, 181.0f, 0.0f ) );	// it never got there, or the rally point was moved meanwhile

	if( s_failed == 0 )
		printf( "rally_inside_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
