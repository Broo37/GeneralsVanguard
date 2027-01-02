// Host test for the rules of the master volume. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\master_volume_test.cpp && master_volume_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXMasterVolume.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXMasterVolumeRule;

int main()
{
	CHECK( gain( 100.0f ) == 1.0f );		// the game as before, bit for bit
	CHECK( gain( 250.0f ) == 1.0f );		// never louder than the mix
	CHECK( std::fabs( gain( 70.0f ) - 0.7f ) < 0.0001f );
	CHECK( gain( 0.0f ) == 0.0f );
	CHECK( gain( -5.0f ) == 0.0f );
	CHECK( percent( std::numeric_limits<float>::quiet_NaN() ) == 0.0f );

	// Chaos's Options screen at 800 x 600: labels at 104, 160 and 220 become 100, 140, 180 and 220
	CHECK( rowTop( 104, 220, 0 ) == 100 );
	CHECK( rowTop( 104, 220, 1 ) == 140 );
	CHECK( rowTop( 104, 220, 2 ) == 180 );
	CHECK( rowTop( 104, 220, 3 ) == 220 );

	if( s_failed == 0 )
		printf( "master_volume_test: all checks passed\n" );
	return s_failed ? 1 : 0;
}
