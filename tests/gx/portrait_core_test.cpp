// Host test for the generals' portraits in GameClient/GXPortrait.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\portrait_core_test.cpp && portrait_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXPortrait.h"

#include <cmath>
#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static bool about( float a, float b )
{
	return std::fabs( a - b ) < 0.001f;
}

static bool is( const GXPortrait::Part &p, float left, float top, float right, float bottom )
{
	return about( p.left, left ) && about( p.top, top ) && about( p.right, right ) && about( p.bottom, bottom );
}

int main()
{
	using namespace GXPortrait;

	// ---- whose file
	CHECK( isOurs( "GXPortrait_nuke.tga" ) && isOurs( "gxportrait_nuke_small.TGA" ) );
	CHECK( !isOurs( "SCGenChallengeWinLoss512_001.tga" ) && !isOurs( "GXPortrait" ) && !isOurs( "" ) && !isOurs( nullptr ) );

	// ---- a general's own picture for a loss and a win, asked for by the front picture's name
	{
		char name[ 64 ];
		CHECK( posed( "GXPortrait_armor.tga", "_lost", name, sizeof( name ) ) && std::strcmp( name, "GXPortrait_armor_lost.tga" ) == 0 );
		CHECK( posed( "GXPortrait_salvage.tga", "_won", name, sizeof( name ) ) && std::strcmp( name, "GXPortrait_salvage_won.tga" ) == 0 );
		CHECK( !posed( "GXPortrait_nuke_lost.tga", "_lost", name, sizeof( name ) ) && name[ 0 ] == 0 );	// has its pose already
		CHECK( !posed( "PAArmorGen_L.tga", "_lost", name, sizeof( name ) ) );															// not ours
		CHECK( !posed( "GXPortrait_armor", "_lost", name, sizeof( name ) ) && !posed( nullptr, "_lost", name, sizeof( name ) ) );
		CHECK( !posed( "GXPortrait_armor.tga", "_lost", name, 25 ) && posed( "GXPortrait_armor.tga", "_lost", name, 26 ) );	// room for the end mark
	}

	// ---- the part a window shows
	CHECK( is( partFor( 300, 300, false ), 0, 0, 1, 1 ) );
	CHECK( is( partFor( 1059, 877, false ), 0, 0, 1, 877.0f / 1059.0f ) );		// the versus screen at 2560 x 1600
	CHECK( is( partFor( 97, 100, false ), 0.015f, 0, 0.985f, 1 ) );						// the Challenge menu at 800 x 600
	CHECK( is( partFor( 2000, 500, false ), 0, 0, 1, LEAST_HEIGHT ) );				// a very wide screen
	CHECK( is( partFor( 0, 0, false ), 0, 0, 1, 1 ) && is( partFor( -5, 10, false ), 0, 0, 1, 1 ) );

	// ---- turned around: the same part, right to left
	CHECK( is( partFor( 1059, 877, true ), 1, 0, 0, 877.0f / 1059.0f ) );
	CHECK( is( partFor( 97, 100, true ), 0.985f, 0, 0.015f, 1 ) );

	// ---- the picture keeps its shape: a pixel is as wide as it is high
	for( int width = 100; width <= 150; width += 7 )
	{
		const Part p = partFor( width, 100, false );
		CHECK( about( width / ( p.right - p.left ), 100 / ( p.bottom - p.top ) ) );
	}

	if( s_failed == 0 )
		printf( "portrait_core_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
