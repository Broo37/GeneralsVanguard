// Host test for the map counts strip. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\map_counts_test.cpp && map_counts_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXMapCounts.h"

#include <cstdio>
#include <cstring>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static bool says( int count, const char *want )
{
	char out[ GXMapCounts::CHARS ];
	GXMapCounts::text( count, out );
	return strcmp( out, want ) == 0;
}

int main()
{
	using namespace GXMapCounts;

	// the numbers
	CHECK( says( 0, "0" ) );
	CHECK( says( 6, "6" ) );
	CHECK( says( 99, "99" ) );
	CHECK( says( 100, "99+" ) );
	CHECK( says( 5000, "99+" ) );
	CHECK( says( -3, "0" ) );

	// when the strip shows
	CHECK( shown( true, 4, 2 ) );
	CHECK( shown( true, 0, 2 ) );
	CHECK( shown( true, 4, 0 ) );
	CHECK( !shown( true, 0, 0 ) );		// nothing to say
	CHECK( !shown( false, 4, 2 ) );		// switched off

	// where it goes: a 300 x 225 picture, 14 pixel font, numbers 8 and 16 pixels wide
	const Strip s = layout( 300, 225, 14, 8, 16 );
	CHECK( s.fits );
	CHECK( s.height == 14 + 2 * PAD );
	CHECK( s.top + s.height == 225 );								// sits on the bottom edge
	CHECK( s.markSize == 14 );
	CHECK( s.supplyMarkX == PAD );
	CHECK( s.supplyTextX == s.supplyMarkX + 14 + GAP );
	CHECK( s.techMarkX == s.supplyTextX + 8 + APART );			// after the first number, whatever its width
	CHECK( s.techTextX == s.techMarkX + 14 + GAP );
	CHECK( s.markY >= s.top && s.markY + s.markSize <= 225 );
	CHECK( s.techTextX + 16 + PAD <= 300 );

	// a picture too small for it gets nothing
	CHECK( !layout( 40, 225, 14, 8, 16 ).fits );				// too narrow
	CHECK( !layout( 300, 50, 14, 8, 16 ).fits );				// the strip would take more than a third
	CHECK( !layout( 300, 225, 0, 8, 16 ).fits );				// no font

	if (s_failed == 0)
		printf( "map_counts_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
