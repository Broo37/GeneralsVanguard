// Host test for the rules of the better battle sound. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\battle_sound_test.cpp && battle_sound_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXBattleSound.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )
#define NEAR( a, b ) ( std::fabs( ( a ) - ( b ) ) < 0.001f )

using namespace GXBattleSoundRule;

int main()
{
	// zoomed in or at the old farthest zoom: as always, and no jump on the way up
	CHECK( nearer( 0.0f ) == 1.0f );
	CHECK( nearer( -50.0f ) == 1.0f );
	CHECK( nearer( CLASSIC_HEIGHT ) == 1.0f );
	CHECK( NEAR( nearer( CLASSIC_HEIGHT + 1.0f ), 1.00333f ) );
	CHECK( NEAR( nearer( 570.0f ), 1.9f ) );		// MaxCameraHeight 450 on a 16:10 screen
	CHECK( nearer( 5000.0f ) == MOST_NEARER );
	CHECK( nearer( std::numeric_limits<float>::quiet_NaN() ) == 1.0f );

	CHECK( voices( 25 ) == 50 );		// Chaos
	CHECK( voices( 16 ) == 48 );
	CHECK( voices( 60 ) == 96 );
	CHECK( voices( 120 ) == 120 );		// never fewer than the mod asks for
	CHECK( voices( 0 ) == 0 );

	CHECK( ofOneKind( 0 ) == 0 );
	CHECK( ofOneKind( 1 ) == 1 );
	CHECK( ofOneKind( 2 ) == 3 );
	CHECK( ofOneKind( 3 ) == 4 );
	CHECK( ofOneKind( 4 ) == 6 );

	// on the line to the microphone; untouched, bit for bit, without a zoom
	CHECK( heardAt( 100.0f, 723.456f, 1.0f ) == 723.456f );
	CHECK( NEAR( heardAt( 100.0f, 500.0f, 2.0f ), 300.0f ) );
	CHECK( NEAR( heardAt( 100.0f, -300.0f, 2.0f ), -100.0f ) );

	if( s_failed == 0 )
		printf( "battle_sound_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
